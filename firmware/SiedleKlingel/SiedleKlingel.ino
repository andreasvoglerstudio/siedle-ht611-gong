/*
  Siedle HT 611-01: elektronischer Klingelton mit ATtiny85
  ========================================================
  Vier Klänge (Auswahl durch fünfmal kurzes Drücken, im EEPROM gespeichert):
    0 = Nr. 73 OM mit Klangschale
    1 = Nr. 74 Tempelglocke (Bonshō)
    2 = Nr. 76 Zen-Schale (Rin)
    3 = Nr. 87 OM 432 Hz mit Klangschale

  Anschlüsse (Schaltplan v3):
    PB3 (Pin 2)  RUF   vom Optokoppler PC123, Low bei Klingelsignal (50 Hz Halbwellen), Pull-up 10 kOhm extern
                 Steckbrett-Test ohne PC123: TEST_BUTTON 1 setzen und einen Taster von PB3 nach GND schalten
    PB4 (Pin 3)  PWM   Timer1 OC1B, 250 kHz Trägerfrequenz, danach RC-Filter und LM386
    PB2 (Pin 7)  EN    High schaltet die Verstärkerversorgung (Q2 und Q1) zu
    PB0, PB1     frei (Pull-up). PB1 kann optional eine LED für "Rechenzeit zu knapp" ansteuern

  Einstellungen in der Arduino-IDE (ATTinyCore, Board "ATtiny25/45/85 (No bootloader)"):
    Chip: ATtiny85, Clock: 16 MHz (PLL), B.O.D.: 2.7 V, Timer 1 Clock: CPU, millis()/micros(): Disabled,
    Programmer: Arduino as ISP. Einmal "Bootloader brennen" (setzt nur die Fuses), dann "Hochladen mit Programmer".
    Der Prototyp läuft mit 16 MHz und den vollen Klängen. Mit 8 MHz (internal) übersetzt der Code ebenfalls,
    Tempelglocke und Schale laufen dann mit weniger Teiltönen. Reicht die Rechenzeit nicht (DEBUG_UNDERRUN = 1,
    LED an PB1 leuchtet), auf 16 MHz wechseln.

  Ablauf:
    Ruhe        Tiefschlaf (Power-down), Aufwachen durch Pegelwechsel an PB3
    Tastendruck Melodie spielen. Bleibt die Taste gehalten, nach 2 s ein zweiter Durchlauf, dann Sperre bis zum Loslassen
    5 Drücke   innerhalb von 12 s: nächste Melodie wählen, speichern und zur Bestätigung einmal abspielen

  Klangerzeugung: Abtastrate 7812,5 Hz, Ausgabe mit linearer Interpolation auf 15625 Hz.
  Glocken: mehrere Sinus-Oszillatoren mit eigener Abklingzeit. Gesang: vorberechnete Einzelwellen (A, O, M), überblendet.
*/

#ifdef HOST
  #ifndef F_CPU
    #define F_CPU 8000000UL
  #endif
  #include <stdint.h>
  #include <string.h>
  #define PROGMEM
  #define pgm_read_byte(p) (*(const uint8_t *)(p))
  #define pgm_read_word(p) (*(const uint16_t *)(p))
  #define memcpy_P memcpy
#else
  #include <avr/io.h>
  #include <avr/interrupt.h>
  #include <avr/sleep.h>
  #include <avr/eeprom.h>
  #include <avr/pgmspace.h>
#endif

// ---------- Einstellungen ----------
#define PRESS_COUNT   5       // Anzahl Tastendrücke zum Wechseln
#define WINDOW_MS     12000   // Zeitfenster ab dem ersten Druck
#define RELEASE_MS    60      // so lange ohne Flanke an PB3 gilt die Taste als losgelassen
#define CONFIRM_MS    30      // nach dem Aufwecken muss innerhalb dieser Zeit eine zweite Flanke kommen
#define PASSES        2       // Durchläufe, wenn die Taste gehalten wird
#define GAP_MS        2000    // Pause zwischen den Durchläufen
#define AMP_ON_MS     20      // Verstärkerversorgung vor dem Ton einschalten
#define OUT_SHIFT     0       // 0 = volle Amplitude (Prototyp), 1 = halbe, 2 = Viertel (zum Testen ruhig 2 wählen)
#define DEBUG_UNDERRUN 0      // 1: PB1 geht auf High, wenn die Rechenzeit nicht reicht (LED mit 1 kOhm)
#define TEST_BUTTON   0       // 1: Steckbrett-Test, Taster direkt an PB3 gegen GND (Pegel statt 50-Hz-Signal)
#define NUM_MELODIES  4
#define MAXOSC        8
#define BUFN          64      // Ringpuffer, Zweierpotenz
#define BUFM          (BUFN - 1)

#if F_CPU >= 16000000UL
  #define SYNTH_FULL 1        // bei 16 MHz genug Rechenzeit für alle Teiltöne
#else
  #define SYNTH_FULL 0        // bei 8 MHz: Tempelglocke 5 statt 7 und Schale 3 statt 4 Oszillatoren
#endif

// ---------- Datentypen und Tabellen ----------
struct OscDef { uint16_t inc; uint8_t a0; uint16_t dec; };
struct MelDef {
  uint8_t nOsc; const OscDef *osc; uint16_t lenMs;
  uint8_t omTab; uint16_t omStart; uint16_t omDur; uint8_t omGain; uint16_t omInc;
};

const int8_t SINTAB[] PROGMEM = {
  0, 3, 6, 9, 12, 16, 19, 22, 25, 28, 31, 34, 37, 40, 43, 46,
  49, 51, 54, 57, 60, 63, 65, 68, 71, 73, 76, 78, 81, 83, 85, 88,
  90, 92, 94, 96, 98, 100, 102, 104, 106, 107, 109, 111, 112, 113, 115, 116,
  117, 118, 120, 121, 122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127,
  127, 127, 127, 127, 126, 126, 126, 125, 125, 124, 123, 122, 122, 121, 120, 118,
  117, 116, 115, 113, 112, 111, 109, 107, 106, 104, 102, 100, 98, 96, 94, 92,
  90, 88, 85, 83, 81, 78, 76, 73, 71, 68, 65, 63, 60, 57, 54, 51,
  49, 46, 43, 40, 37, 34, 31, 28, 25, 22, 19, 16, 12, 9, 6, 3,
  0, -3, -6, -9, -12, -16, -19, -22, -25, -28, -31, -34, -37, -40, -43, -46,
  -49, -51, -54, -57, -60, -63, -65, -68, -71, -73, -76, -78, -81, -83, -85, -88,
  -90, -92, -94, -96, -98, -100, -102, -104, -106, -107, -109, -111, -112, -113, -115, -116,
  -117, -118, -120, -121, -122, -122, -123, -124, -125, -125, -126, -126, -126, -127, -127, -127,
  -127, -127, -127, -127, -126, -126, -126, -125, -125, -124, -123, -122, -122, -121, -120, -118,
  -117, -116, -115, -113, -112, -111, -109, -107, -106, -104, -102, -100, -98, -96, -94, -92,
  -90, -88, -85, -83, -81, -78, -76, -73, -71, -68, -65, -63, -60, -57, -54, -51,
  -49, -46, -43, -40, -37, -34, -31, -28, -25, -22, -19, -16, -12, -9, -6, -3
};

const uint16_t QSTAB[] PROGMEM = {
  0, 0, 1, 2, 4, 6, 9, 12, 16, 20, 25, 30,
  36, 42, 49, 56, 64, 72, 81, 90, 100, 110, 121, 132,
  144, 156, 169, 182, 196, 210, 225, 240, 256, 272, 289, 306,
  324, 342, 361, 380, 400, 420, 441, 462, 484, 506, 529, 552,
  576, 600, 625, 650, 676, 702, 729, 756, 784, 812, 841, 870,
  900, 930, 961, 992, 1024, 1056, 1089, 1122, 1156, 1190, 1225, 1260,
  1296, 1332, 1369, 1406, 1444, 1482, 1521, 1560, 1600, 1640, 1681, 1722,
  1764, 1806, 1849, 1892, 1936, 1980, 2025, 2070, 2116, 2162, 2209, 2256,
  2304, 2352, 2401, 2450, 2500, 2550, 2601, 2652, 2704, 2756, 2809, 2862,
  2916, 2970, 3025, 3080, 3136, 3192, 3249, 3306, 3364, 3422, 3481, 3540,
  3600, 3660, 3721, 3782, 3844, 3906, 3969, 4032, 4096, 4160, 4225, 4290,
  4356, 4422, 4489, 4556, 4624, 4692, 4761, 4830, 4900, 4970, 5041, 5112,
  5184, 5256, 5329, 5402, 5476, 5550, 5625, 5700, 5776, 5852, 5929, 6006,
  6084, 6162, 6241, 6320, 6400, 6480, 6561, 6642, 6724, 6806, 6889, 6972,
  7056, 7140, 7225, 7310, 7396, 7482, 7569, 7656, 7744, 7832, 7921, 8010,
  8100, 8190, 8281, 8372, 8464, 8556, 8649, 8742, 8836, 8930, 9025, 9120,
  9216, 9312, 9409, 9506, 9604, 9702, 9801, 9900, 10000, 10100, 10201, 10302,
  10404, 10506, 10609, 10712, 10816, 10920, 11025, 11130, 11236, 11342, 11449, 11556,
  11664, 11772, 11881, 11990, 12100, 12210, 12321, 12432, 12544, 12656, 12769, 12882,
  12996, 13110, 13225, 13340, 13456, 13572, 13689, 13806, 13924, 14042, 14161, 14280,
  14400, 14520, 14641, 14762, 14884, 15006, 15129, 15252, 15376, 15500, 15625, 15750,
  15876, 16002, 16129, 16256, 16384, 16512, 16641, 16770, 16900, 17030, 17161, 17292,
  17424, 17556, 17689, 17822, 17956, 18090, 18225, 18360, 18496, 18632, 18769, 18906,
  19044, 19182, 19321, 19460, 19600, 19740, 19881, 20022, 20164, 20306, 20449, 20592,
  20736, 20880, 21025, 21170, 21316, 21462, 21609, 21756, 21904, 22052, 22201, 22350,
  22500, 22650, 22801, 22952, 23104, 23256, 23409, 23562, 23716, 23870, 24025, 24180,
  24336, 24492, 24649, 24806, 24964, 25122, 25281, 25440, 25600, 25760, 25921, 26082,
  26244, 26406, 26569, 26732, 26896, 27060, 27225, 27390, 27556, 27722, 27889, 28056,
  28224, 28392, 28561, 28730, 28900, 29070, 29241, 29412, 29584, 29756, 29929, 30102,
  30276, 30450, 30625, 30800, 30976, 31152, 31329, 31506, 31684, 31862, 32041, 32220,
  32400, 32580, 32761, 32942, 33124, 33306, 33489, 33672, 33856, 34040, 34225, 34410,
  34596, 34782, 34969, 35156, 35344, 35532, 35721, 35910, 36100, 36290, 36481, 36672,
  36864, 37056, 37249, 37442, 37636, 37830, 38025, 38220, 38416, 38612, 38809, 39006,
  39204, 39402, 39601, 39800, 40000, 40200, 40401, 40602, 40804, 41006, 41209, 41412,
  41616, 41820, 42025, 42230, 42436, 42642, 42849, 43056, 43264, 43472, 43681, 43890,
  44100, 44310, 44521, 44732, 44944, 45156, 45369, 45582, 45796, 46010, 46225, 46440,
  46656, 46872, 47089, 47306, 47524, 47742, 47961, 48180, 48400, 48620, 48841, 49062,
  49284, 49506, 49729, 49952, 50176, 50400, 50625, 50850, 51076, 51302, 51529, 51756,
  51984, 52212, 52441, 52670, 52900, 53130, 53361, 53592, 53824, 54056, 54289, 54522,
  54756, 54990, 55225, 55460, 55696, 55932, 56169, 56406, 56644, 56882, 57121, 57360,
  57600, 57840, 58081, 58322, 58564, 58806, 59049, 59292, 59536, 59780, 60025, 60270,
  60516, 60762, 61009, 61256, 61504, 61752, 62001, 62250, 62500, 62750, 63001, 63252,
  63504, 63756, 64009, 64262, 64516, 64770, 65025, 65280
};

const int8_t OMTAB[2][3][128] PROGMEM = {
  {
    {0, 32, 56, 69, 74, 74, 71, 65, 53, 37, 18, 2, -9, -15, -17, -17, -16, -15, -12, -8, -3, 2, 6, 8, 9, 12, 15, 18, 21, 22, 22, 22, 20, 18, 14, 10, 5, 0, -5, -8, -9, -9, -8, -6, -3, 0, 4, 7, 10, 11, 12, 11, 10, 8, 6, 3, 1, -1, -3, -3, -4, -3, -2, -1, 0, 1, 2, 3, 4, 3, 3, 1, -1, -3, -6, -8, -10, -11, -12, -11, -10, -7, -4, 0, 3, 6, 8, 9, 9, 8, 5, 0, -5, -10, -14, -18, -20, -22, -22, -22, -21, -18, -15, -12, -9, -8, -6, -2, 3, 8, 12, 15, 16, 17, 17, 15, 9, -2, -18, -37, -53, -65, -71, -74, -74, -69, -56, -32},
    {0, 34, 63, 83, 97, 109, 119, 126, 127, 121, 110, 97, 85, 74, 65, 55, 44, 34, 25, 20, 16, 13, 10, 6, 2, -1, -3, -5, -8, -10, -13, -15, -15, -14, -13, -10, -7, -4, 0, 5, 10, 15, 19, 23, 26, 28, 29, 29, 29, 28, 26, 23, 20, 17, 14, 11, 9, 6, 4, 3, 2, 1, 1, 0, 0, 0, -1, -1, -2, -3, -4, -6, -9, -11, -14, -17, -20, -23, -26, -28, -29, -29, -29, -28, -26, -23, -19, -15, -10, -5, 0, 4, 7, 10, 13, 14, 15, 15, 13, 10, 8, 5, 3, 1, -2, -6, -10, -13, -16, -20, -25, -34, -44, -55, -65, -74, -85, -97, -110, -121, -127, -126, -119, -109, -97, -83, -63, -34},
    {0, 22, 39, 52, 61, 69, 77, 83, 87, 88, 88, 88, 90, 94, 99, 103, 106, 109, 110, 111, 111, 109, 105, 99, 93, 85, 78, 72, 66, 60, 54, 49, 44, 40, 36, 32, 28, 23, 18, 13, 8, 4, -1, -5, -8, -11, -13, -14, -15, -16, -16, -16, -16, -15, -15, -14, -13, -13, -12, -10, -9, -7, -5, -2, 0, 2, 5, 7, 9, 10, 12, 13, 13, 14, 15, 15, 16, 16, 16, 16, 15, 14, 13, 11, 8, 5, 1, -4, -8, -13, -18, -23, -28, -32, -36, -40, -44, -49, -54, -60, -66, -72, -78, -85, -93, -99, -105, -109, -111, -111, -110, -109, -106, -103, -99, -94, -90, -88, -88, -88, -87, -83, -77, -69, -61, -52, -39, -22},
  },
  {
    {0, 17, 32, 45, 54, 60, 63, 64, 64, 63, 61, 57, 53, 46, 39, 30, 20, 11, 3, -4, -8, -11, -13, -13, -13, -12, -12, -11, -10, -10, -8, -7, -5, -3, -2, -1, -1, -1, -1, -2, -2, -2, -2, 0, 1, 3, 5, 7, 10, 12, 14, 16, 17, 19, 20, 21, 21, 20, 19, 17, 14, 11, 7, 4, 0, -4, -7, -11, -14, -17, -19, -20, -21, -21, -20, -19, -17, -16, -14, -12, -10, -7, -5, -3, -1, 0, 2, 2, 2, 2, 1, 1, 1, 1, 2, 3, 5, 7, 8, 10, 10, 11, 12, 12, 13, 13, 13, 11, 8, 4, -3, -11, -20, -30, -39, -46, -53, -57, -61, -63, -64, -64, -63, -60, -54, -45, -32, -17},
    {0, 20, 39, 56, 70, 81, 90, 98, 105, 112, 118, 123, 126, 127, 126, 122, 116, 110, 102, 95, 88, 82, 76, 70, 63, 57, 50, 42, 35, 29, 23, 18, 13, 9, 5, 1, -3, -8, -13, -17, -22, -26, -30, -33, -37, -39, -42, -45, -47, -49, -50, -51, -51, -50, -48, -45, -42, -39, -34, -30, -24, -19, -13, -6, 0, 6, 13, 19, 24, 30, 34, 39, 42, 45, 48, 50, 51, 51, 50, 49, 47, 45, 42, 39, 37, 33, 30, 26, 22, 17, 13, 8, 3, -1, -5, -9, -13, -18, -23, -29, -35, -42, -50, -57, -63, -70, -76, -82, -88, -95, -102, -110, -116, -122, -126, -127, -126, -123, -118, -112, -105, -98, -90, -81, -70, -56, -39, -20},
    {0, 12, 23, 33, 41, 47, 53, 57, 62, 66, 70, 74, 77, 80, 81, 82, 83, 83, 83, 84, 86, 89, 91, 94, 97, 100, 102, 103, 105, 106, 106, 107, 107, 107, 107, 105, 104, 101, 98, 94, 91, 87, 83, 80, 76, 73, 70, 66, 63, 59, 56, 52, 49, 46, 42, 39, 35, 31, 27, 23, 19, 14, 9, 5, 0, -5, -9, -14, -19, -23, -27, -31, -35, -39, -42, -46, -49, -52, -56, -59, -63, -66, -70, -73, -76, -80, -83, -87, -91, -94, -98, -101, -104, -105, -107, -107, -107, -107, -106, -106, -105, -103, -102, -100, -97, -94, -91, -89, -86, -84, -83, -83, -83, -82, -81, -80, -77, -74, -70, -66, -62, -57, -53, -47, -41, -33, -23, -12},
  },
};

// 73 OM mit Klangschale
const OscDef OSC0[] PROGMEM = {
  { 7382, 32, 134 },
  { 7387, 32, 134 },
  { 20005, 16, 201 },
};
#if SYNTH_FULL
// 74 Tempelglocke (Bonsho) (voll)
const OscDef OSC1[] PROGMEM = {
  { 3288, 48, 252 },
  { 3294, 48, 252 },
  { 3913, 29, 336 },
  { 4933, 24, 419 },
  { 6577, 34, 503 },
  { 6583, 34, 503 },
  { 8221, 14, 587 },
};
#else
// 74 Tempelglocke (Bonsho) (reduziert)
const OscDef OSC1[] PROGMEM = {
  { 3288, 58, 252 },
  { 3294, 58, 252 },
  { 3913, 34, 336 },
  { 6577, 40, 503 },
  { 6583, 40, 503 },
};
#endif
// 76 Zen-Schale (Rin)
const OscDef OSC2[] PROGMEM = {
  { 7382, 92, 134 },
  { 7387, 92, 134 },
  { 20005, 46, 201 },
};
#if SYNTH_FULL
// 87 OM 432 Hz mit Klangschale (voll)
const OscDef OSC3[] PROGMEM = {
  { 3624, 29, 134 },
  { 3629, 29, 134 },
  { 9821, 15, 201 },
  { 18663, 7, 268 },
};
#else
// 87 OM 432 Hz mit Klangschale (reduziert)
const OscDef OSC3[] PROGMEM = {
  { 3624, 32, 134 },
  { 3629, 32, 134 },
  { 9821, 16, 201 },
};
#endif

const MelDef MELS[NUM_MELODIES] PROGMEM = {
  { 3, OSC0, 5300, 0, 1000, 3800, 170, 1091 },  // 73 OM mit Klangschale
#if SYNTH_FULL
  { 7, OSC1, 5100, 255, 0, 0, 0, 0 },
#else
  { 5, OSC1, 5100, 255, 0, 0, 0, 0 },
#endif
  { 3, OSC2, 5100, 255, 0, 0, 0, 0 },  // 76 Zen-Schale (Rin)
#if SYNTH_FULL
  { 4, OSC3, 5300, 1, 1000, 3800, 170, 1812 },
#else
  { 3, OSC3, 5300, 1, 1000, 3800, 170, 1812 },
#endif
};


// ---------- Klangerzeugung (rechnerisch, ohne Hardware) ----------
struct Osc { uint16_t ph, inc, amp, dec; };
static Osc osc[MAXOSC];
static uint8_t nOsc;
static MelDef cur;
static uint16_t tick, tMs;
static uint8_t sub;
static uint16_t omPh1, omPh2, omIncNow, lfoPh;
static uint8_t omVX, omVY, omW, omEnv;
static const int8_t *omX, *omY;   // Zeiger auf die beiden aktuellen Vokal-Wellenformen

// Produkt Vorzeichenwert (-255..255) mal 0..255 über Viertelquadrat-Tabelle (der ATtiny85 hat keinen Multiplizierer)
static inline uint16_t mulMag(uint16_t m, uint8_t a) {
  uint16_t d = (m > a) ? (m - a) : (a - m);
  return pgm_read_word(&QSTAB[m + a]) - pgm_read_word(&QSTAB[d]);
}
static inline int16_t mulSU(int16_t s, uint8_t a) {      // Ergebnis muss in int16 passen
  if (s < 0) return -(int16_t)mulMag((uint16_t)(-s), a);
  return (int16_t)mulMag((uint16_t)s, a);
}
static inline int16_t mulSU8(int16_t s, uint8_t a) {     // (s * a) >> 8, vorzeichenrichtig
  if (s < 0) return -(int16_t)(mulMag((uint16_t)(-s), a) >> 8);
  return (int16_t)(mulMag((uint16_t)s, a) >> 8);
}

static void synthStart(uint8_t idx) {
  memcpy_P(&cur, &MELS[idx], sizeof(MelDef));
  nOsc = cur.nOsc;
  for (uint8_t i = 0; i < nOsc; i++) {
    OscDef o;
    memcpy_P(&o, &cur.osc[i], sizeof(OscDef));
    osc[i].ph = 0; osc[i].inc = o.inc; osc[i].amp = (uint16_t)o.a0 << 8; osc[i].dec = o.dec;
  }
  tick = 0; tMs = 0; sub = 0;
  omPh1 = 0; omPh2 = 0; lfoPh = 0; omEnv = 0; omW = 0; omVX = 0; omVY = 0;
  omIncNow = cur.omInc;
  if (cur.omTab != 255) { omX = OMTAB[cur.omTab][0]; omY = omX; }
}

// Steuertakt alle 64 Abtastwerte (8,192 ms). Gibt 1 zurück, wenn die Melodie zu Ende ist.
static uint8_t controlTick() {
  tick++;
  tMs = (uint16_t)(((uint32_t)tick * 8192UL) / 1000UL);
  uint8_t fade = (cur.lenMs > 150 && tMs > cur.lenMs - 150);
  for (uint8_t i = 0; i < nOsc; i++) {
    Osc *o = &osc[i];
    o->amp -= (uint16_t)(((uint32_t)o->amp * o->dec) >> 16);
    if (fade) o->amp -= o->amp >> 2;
  }
  if (cur.omTab != 255) {
    if (tMs < cur.omStart) {
      omEnv = 0;
    } else {
      uint16_t e = tMs - cur.omStart;
      uint16_t env;
      if (e < 350) env = (uint32_t)e * 255 / 350;
      else if (e <= cur.omDur) env = 255;
      else { uint16_t r = e - cur.omDur; env = (r >= 400) ? 0 : 255 - (uint32_t)r * 255 / 400; }
      omEnv = (uint8_t)(((uint16_t)env * cur.omGain) / 255);
      // Vokalverlauf: A (0 bis 25 %), A zu O (25 bis 40 %), O (bis 55 %), O zu M (bis 70 %), M
      uint16_t u = (e >= cur.omDur) ? 255 : (uint16_t)((uint32_t)e * 256 / cur.omDur);
      if (u < 64)       { omVX = 0; omVY = 0; omW = 0; }
      else if (u < 102) { omVX = 0; omVY = 1; omW = (uint8_t)(((u - 64) * 255UL) / 38); }
      else if (u < 141) { omVX = 1; omVY = 1; omW = 0; }
      else if (u < 179) { omVX = 1; omVY = 2; omW = (uint8_t)(((u - 141) * 255UL) / 38); }
      else              { omVX = 2; omVY = 2; omW = 0; }
      omX = OMTAB[cur.omTab][omVX];
      omY = OMTAB[cur.omTab][omVY];
    }
    // Vibrato 5,5 Hz, Tiefe ca. 0,8 Prozent
    lfoPh += 2953;
    int8_t l = (int8_t)pgm_read_byte(&SINTAB[lfoPh >> 8]);
    omIncNow = cur.omInc + (int16_t)(((int16_t)(cur.omInc >> 7) * l) >> 7);
  }
  return tMs >= cur.lenMs;
}

// Ein Abtastwert (0..255, Mitte 128). done wird gesetzt, wenn die Melodie zu Ende ist.
static uint8_t synthNext(uint8_t *done) {
  int16_t acc = 0;
  Osc *o = osc;
  for (uint8_t i = nOsc; i; i--, o++) {
    o->ph += o->inc;
    int8_t s = (int8_t)pgm_read_byte(&SINTAB[o->ph >> 8]);
    uint8_t a = (uint8_t)(o->amp >> 8);
    if (s < 0) acc -= (int16_t)mulMag((uint16_t)(-s), a);
    else       acc += (int16_t)mulMag((uint16_t)s, a);
  }
  if (cur.omTab != 255 && omEnv) {
    omPh1 += omIncNow;
    omPh2 += omIncNow + (omIncNow >> 8) + (omIncNow >> 10);   // zweite Stimme ca. 0,5 Prozent höher
    uint8_t i1 = omPh1 >> 9, i2 = omPh2 >> 9;
    int16_t x = ((int16_t)(int8_t)pgm_read_byte(omX + i1) + (int8_t)pgm_read_byte(omX + i2)) >> 1;
    int16_t m = x;
    if (omW) {
      int16_t y = ((int16_t)(int8_t)pgm_read_byte(omY + i1) + (int8_t)pgm_read_byte(omY + i2)) >> 1;
      m = x + mulSU8(y - x, omW);
    }
    acc += mulSU(m, omEnv);
  }
  *done = 0;
  if (++sub >= 64) { sub = 0; *done = controlTick(); }
  int16_t y8 = acc >> 8;
  if (y8 > 127) y8 = 127;
  if (y8 < -127) y8 = -127;
  return (uint8_t)(128 + (y8 >> OUT_SHIFT));
}

#ifndef HOST
// ---------- Hardware ----------
#define PIN_EN    PB2
#define PIN_RUF   PB3
#define PIN_PWM   PB4

static volatile uint8_t buf[BUFN];
static volatile uint8_t wr, rd;
static volatile uint8_t streaming;
static volatile uint8_t underrun;
static volatile uint16_t ms;
static volatile uint16_t msAcc;

// Interrupt alle 64 us (15625 Hz): Zeitbasis und Ausgabe mit Interpolation
ISR(TIMER0_COMPA_vect) {
  static uint8_t odd, last;
  msAcc += 64;
  if (msAcc >= 1000) { msAcc -= 1000; ms++; }
  if (!streaming) { OCR1B = 128; odd = 0; last = 128; return; }
  if (!odd) {
    if (rd != wr) last = buf[rd]; else underrun = 1;
    OCR1B = last;
    odd = 1;
  } else {
    uint8_t nx = (rd + 1) & BUFM, nv = last;
    if (nx != wr) { nv = buf[nx]; rd = nx; } else underrun = 1;
    OCR1B = ((uint16_t)last + nv) >> 1;
    odd = 0;
  }
}

ISR(PCINT0_vect) { }   // nur zum Aufwecken

static uint16_t getMs() { uint16_t t; do { t = ms; } while (t != ms); return t; }

static void startActive() {
  PLLCSR = (1 << PLLE);
  while (!(PLLCSR & (1 << PLOCK))) { }
  PLLCSR |= (1 << PCKE);
  TCCR1 = (1 << CS10);                         // Timer1 mit 64 MHz, Teiler 1
  GTCCR = (1 << PWM1B) | (1 << COM1B1);        // PWM an OC1B (PB4)
  OCR1C = 255; OCR1B = 128;
  DDRB |= (1 << PIN_PWM);
  TCCR0A = (1 << WGM01);                       // Timer0 CTC
  TCCR0B = (1 << CS01);                        // Teiler 8
  OCR0A = (F_CPU / 8 / 15625) - 1;             // 15625 Hz (63 bei 8 MHz, 127 bei 16 MHz)
  TCNT0 = 0;
  msAcc = 0;
  TIMSK = (1 << OCIE0A);
}

static void stopActive() {
  TIMSK &= ~(1 << OCIE0A);
  TCCR0B = 0;
  TCCR1 = 0; GTCCR = 0;
  PLLCSR = 0;
  PORTB &= ~(1 << PIN_PWM);
}

enum { S_IDLE, S_PRE, S_PLAY, S_GAP };
static uint8_t state = S_IDLE;
static uint8_t melody, passes, cnt, pressed, pending, prevPin;
static uint16_t stateAt, resumeAt, firstMs, lastEdge, pendingAt;
#if TEST_BUTTON
static uint8_t btnRaw, btnStable;
static uint16_t btnAt;
#endif

static void beginPlay(uint16_t now) {
  streaming = 0; rd = 0; wr = 0;
  PORTB |= (1 << PIN_EN);
  state = S_PRE; stateAt = now;
}

static void endPlay(uint16_t now) {
  streaming = 0;
  PORTB &= ~(1 << PIN_EN);
  if (pressed && passes < PASSES) { state = S_GAP; resumeAt = now + GAP_MS; }
  else state = S_IDLE;
}

static void onPressStart(uint16_t now) {
  if (cnt == 0 || (uint16_t)(now - firstMs) > WINDOW_MS) { cnt = 0; firstMs = now; }
  cnt++;
  if (cnt >= PRESS_COUNT) {
    cnt = 0;
    melody = (melody + 1) % NUM_MELODIES;
    eeprom_update_byte((uint8_t *)0, melody);
    streaming = 0; PORTB &= ~(1 << PIN_EN);
    passes = 1;
    beginPlay(now);
    return;
  }
  if (state == S_IDLE || state == S_GAP) { passes = 1; beginPlay(now); }
}

static void runSound(uint16_t now) {
  switch (state) {
    case S_PRE:
      if ((uint16_t)(now - stateAt) >= AMP_ON_MS) {
        synthStart(melody);
        uint8_t done = 0;
        while (((wr + 1) & BUFM) != rd) { buf[wr] = synthNext(&done); wr = (wr + 1) & BUFM; if (done) break; }
        streaming = 1;
        state = S_PLAY;
      }
      break;
    case S_PLAY: {
      uint8_t done = 0;
      while (!done && ((wr + 1) & BUFM) != rd) { buf[wr] = synthNext(&done); wr = (wr + 1) & BUFM; }
      if (done) endPlay(now);                 // Reste im Puffer sind wegen des Ausblendens praktisch still
      break;
    }
    case S_GAP:
      if (!pressed) state = S_IDLE;
      else if ((int16_t)(now - resumeAt) >= 0) { passes++; beginPlay(now); }
      break;
    default: break;
  }
#if DEBUG_UNDERRUN
  if (underrun) PORTB |= (1 << PB1);
#endif
}

static void goSleep() {
  stopActive();
  PORTB &= ~(1 << PIN_EN);
  GIFR = (1 << PCIF);
  PCMSK |= (1 << PCINT3);
  GIMSK |= (1 << PCIE);
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  cli();
  sleep_enable();
  sei();
  sleep_cpu();
  sleep_disable();
  GIMSK &= ~(1 << PCIE);
  startActive();
  uint16_t now = getMs();
  prevPin = PINB & (1 << PIN_RUF);
  pending = 1; pendingAt = now; lastEdge = now;
#if TEST_BUTTON
  btnRaw = 0; btnStable = 0; btnAt = now;     // ein noch gehaltener Taster wird nach dem Entprellen erkannt
#endif
}

void setup() {
  cli();
  ADCSRA = 0;                                   // ADC aus
  ACSR |= (1 << ACD);                           // Analogkomparator aus
  DDRB = (1 << PIN_EN) | (1 << PIN_PWM);        // EN und PWM Ausgang
  PORTB = (1 << PB0) | (1 << PB1) | (1 << PIN_RUF);   // freie Pins und RUF mit Pull-up
#if DEBUG_UNDERRUN
  DDRB |= (1 << PB1); PORTB &= ~(1 << PB1);
#endif
  melody = eeprom_read_byte((uint8_t *)0);
  if (melody >= NUM_MELODIES) melody = 0;
  startActive();
  sei();
  prevPin = PINB & (1 << PIN_RUF);
}

void loop() {
  uint16_t now = getMs();
#if TEST_BUTTON
  // Taster direkt an PB3 gegen GND: gedrückt = Low, entprellt mit 20 ms
  uint8_t raw = !(PINB & (1 << PIN_RUF));
  if (raw != btnRaw) { btnRaw = raw; btnAt = now; }
  if (btnRaw != btnStable && (uint16_t)(now - btnAt) >= 20) {
    btnStable = btnRaw;
    if (btnStable) { pressed = 1; onPressStart(now); }
    else pressed = 0;
  }
  if (pending && (uint16_t)(now - pendingAt) > CONFIRM_MS) pending = 0;
#else
  uint8_t pin = PINB & (1 << PIN_RUF);
  if (pin != prevPin) {
    prevPin = pin; lastEdge = now;
    if (pending) { pending = 0; pressed = 1; onPressStart(pendingAt); }
    else if (!pressed) { pressed = 1; onPressStart(now); }
  }
  if (pending && (uint16_t)(now - pendingAt) > CONFIRM_MS) pending = 0;
  if (pressed && (uint16_t)(now - lastEdge) > RELEASE_MS) pressed = 0;
#endif
  runSound(now);
  if (state == S_IDLE && !pressed && !pending) {
    if (cnt && (uint16_t)(now - firstMs) > WINDOW_MS) cnt = 0;
    if (!cnt) goSleep();
  }
}
#endif  // HOST
