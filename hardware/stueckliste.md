# Stückliste

Schaltplan: [Blatt 1 Versorgung](schaltplan-1-versorgung.svg), [Blatt 2 Steuerung](schaltplan-2-steuerung.svg), [Blatt 3 Verstärker](schaltplan-3-verstaerker.svg). Aufbau auf Lochrasterplatine 3 × 7 cm: [Platinenplan](platinenplan.svg).

| Bezeichnung | Wert / Typ | Hinweis |
|---|---|---|
| BR1 bis BR4, D1 | 1N4003 | Brückengleichrichter, D1 antiparallel zur Optokoppler-LED |
| D2 | 1N4003 | optional, nur mit C13 sinnvoll (Schutz von U2 gegen Rückstrom) |
| RS | 10 Ω, mindestens 1 W | begrenzt den Ladestrom der Pufferelkos (ca. 1,7 A beim Einschalten) |
| R1 | 3,3 kΩ | Vorwiderstand Optokoppler |
| R2, R4, R8 | 10 kΩ | |
| R3 | 1 kΩ | PWM-Filter mit C7 |
| R5, R9 | 100 kΩ | |
| R6 | 4,7 kΩ | |
| R7 | 47 kΩ | |
| R10 | 10 Ω | Zobel-Glied mit C12 |
| P1 | 10 kΩ Trimmer | Lautstärke |
| C1 | 2 × 2200 µF / 25 V | Puffer, extern am Kabel |
| C2, C3 | 0,33 µF | |
| C4, C5, C6 | 100 nF | C5 mindestens 25 V, C6 optional |
| C7 | 15 nF | PWM-Filter, Grenzfrequenz ca. 11 kHz |
| C8 | 1 µF | Koppelkondensator vor dem LM386 |
| C9 | 220 µF, mindestens 16 V | Ausgangskondensator Lautsprecher |
| C10 | 10 µF, mindestens 16 V | |
| C12 | 47 bis 100 nF | Zobel-Glied mit R10, 100 nF empfohlen |
| C13 | 220 µF, mindestens 16 V | optional, Reservoir am LM386, brachte beim Prototyp keine hörbare Verbesserung |
| U1 | 78L05 (TO-92) | Dauerversorgung ATtiny |
| U2 | L7809CV (TO-220) | Verstärkerversorgung, nur beim Klingeln eingeschaltet. Mit L7805CV geht es auch, dann leiser |
| Q1 | BC327-25 (PNP) | schaltet U2 |
| Q2 | BC547C (NPN) | steuert Q1 |
| U3 | PC123 | Optokoppler für das Rufsignal |
| U4 | LM386 mit DIP-8-Sockel | Verstärker |
| U5 | ATtiny85-20PU mit DIP-8-Sockel | Klangerzeugung |
| LS | Lautsprecher 8 Ω, rund, 50 mm Durchmesser, 8 mm hoch | Modell nicht beschriftet. Passt in den Lautsprecherhalter |

Empfohlene Ergänzung (im Prototyp nicht eingebaut): TVS- oder Z-Diode ca. 24 V parallel zu C1 als Schutz gegen Spannungsspitzen.
