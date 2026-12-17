# Firmware

Quellcode: [SiedleKlingel/SiedleKlingel.ino](SiedleKlingel/SiedleKlingel.ino), Arduino mit [ATTinyCore](https://github.com/SpenceKonde/ATTinyCore) für den ATtiny85.

## Aufspielen

1. Arduino-IDE mit ATTinyCore. Board: „ATtiny25/45/85 (No bootloader)“, Chip: ATtiny85, Clock Source: 16 MHz (PLL), B.O.D. Level: 2.7 V, Timer 1 Clock: CPU, millis()/micros(): Disabled.
2. Programmieren über einen Arduino als ISP (Programmer: „Arduino as ISP“), der ATtiny steckt dazu in einer Fassung auf dem Steckbrett.
3. Einmal „Bootloader brennen“ (setzt nur die Fuses), danach „Hochladen mit Programmer“.
4. Erste Tests mit `OUT_SHIFT 2` (leise) und P1 am unteren Anschlag, dann Lautstärke einstellen.

Übersetzt mit `arduino-cli` und ATTinyCore 1.5.2: ca. 5,2 KB Flash (63 %), 190 Bytes RAM.

## Einstellungen im Code

| Konstante | Standard | Wirkung |
|---|---|---|
| PRESS_COUNT | 5 | Tastendrücke für den Klangwechsel |
| WINDOW_MS | 12000 | Zeitfenster dafür, ab dem ersten Druck |
| RELEASE_MS | 60 | so lange ohne Flanke gilt die Taste als losgelassen |
| PASSES | 2 | Durchläufe bei gehaltener Taste |
| GAP_MS | 2000 | Pause zwischen den Durchläufen |
| OUT_SHIFT | 0 | Ausgangspegel: 0 voll (Prototyp), 1 halb, 2 Viertel |
| DEBUG_UNDERRUN | 0 | 1: LED (mit 1 kΩ) an PB1 leuchtet, wenn die Rechenzeit nicht reicht |
| TEST_BUTTON | 0 | 1: Steckbrett-Test mit Taster von PB3 nach GND. Für den Einbau wieder 0 |

## Taktfrequenz und Rechenzeit

Der Prototyp läuft mit **16 MHz (PLL)**. Der ATtiny85 hat keinen Hardware-Multiplizierer, die Klangsynthese nutzt eine Viertelquadrat-Tabelle und lastet den Chip bei 16 MHz zu etwa 40 % aus (geschätzt). Mit 8 MHz (internal) übersetzt der Code ebenfalls, Tempelglocke und Schale laufen dann mit weniger Teiltönen (5 statt 7 bzw. 3 statt 4), die Auslastung liegt bei etwa 75 bis 85 %. Knistert oder stottert der Ton, `DEBUG_UNDERRUN 1` setzen und prüfen.

Hinweis: Der Quellcode ist der dokumentierte Stand vom 27.11.2026, mit `OUT_SHIFT 0` wie beim Prototyp. Die tatsächlich aufgespielte Datei ist nicht erhalten, kleine Abweichungen sind deshalb nicht ausgeschlossen.

## Signal am Eingang

PB3 ist in Ruhe High (Pull-up R2). Beim Klingeln zieht der Optokoppler PB3 im 50-Hz-Takt auf Low. Die Firmware wertet deshalb Flanken aus, nicht den Pegel. Ein einfacher Taster funktioniert nur mit `TEST_BUTTON 1`.

## Tabellen-Generator

[tools/tabellen_generator.py](tools/tabellen_generator.py) berechnet die Klangtabellen (Teiltöne, Abklingzeiten, Wellenformen), die im Quellcode stehen. Nur nötig, wenn Klänge verändert werden sollen.
