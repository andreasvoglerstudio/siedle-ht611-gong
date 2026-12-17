# Siedle HT 611-01: Tempelglocke statt Rasselwecker

Umbau eines analogen Siedle-Haustelefons HT 611-01: Der mechanische Rasselwecker wird durch einen elektronischen Klingelton mit ATtiny85, LM386 und Lautsprecher ersetzt. Vier Klänge stehen zur Wahl, darunter eine Tempelglocke nach dem Vorbild einer japanischen Bonshō. Der Umbau ist rückbaubar und arbeitet nur mit der Kleinspannung der Anlage (ca. 12 V AC).

> **Kein offizielles Siedle-Produkt.** Dieses Projekt steht in keiner Verbindung zu S. Siedle & Söhne. „Siedle“ wird nur zur Beschreibung des Geräts verwendet.

*[English summary below](#english-summary)*

![Eingebauter Klingelton im geöffneten HT 611-01](docs/fotos/eingebaut-mit-lautsprecher.jpg)

**So klingt es am Gerät:** Tempelglocke (Bonshō), aufgenommen am eingebauten HT 611-01 (6 s, mit Ton). Bild anklicken zum Abspielen.

[![Video: Tempelglocke am eingebauten HT 611-01](docs/video/tempelglocke-bonsho-vorschau.jpg)](https://andreasvoglerstudio.github.io/siedle-ht611-gong/docs/video/tempelglocke-bonsho.mp4)

## English summary

This project replaces the mechanical rattling bell of an analogue Siedle HT 611-01 intercom handset with an electronic chime. An ATtiny85 synthesises four sounds (a Japanese bonshō temple bell, a Zen singing bowl and two OM chants with singing bowl) via PWM, and an LM386 drives a 50 mm speaker. Pressing the bell button five times in quick succession selects the next sound, which is stored in EEPROM.

- **Power:** taken from terminals I and c (12.9 V AC, permanently present), bridge rectifier, 2 × 2200 µF buffer, 78L05 for the ATtiny
- **Ring detection:** terminals 7 and c via a PC123 optocoupler, galvanically isolated
- **Amplifier:** L7809 and LM386 are only powered while ringing
- **Current:** 3.5 mA standby, 40 to 110 mA while ringing (the original Siedle chime ZGO 611-0 is rated 10 mA standby, 200 mA max.)
- **Reversible:** the board sits on a 3D-printed holder in place of the old bell

The documentation is in German. Schematics ([hardware/](hardware/)), firmware ([firmware/](firmware/), Arduino with ATTinyCore, 16 MHz PLL) and STL files ([3d/](3d/)) should be usable without it. Measured on a single unit only: check the terminal voltages on your own device before connecting anything, and keep in mind that intercom systems are often shared with other flats. Known limitations: slight hiss during playback, no surge protection on the supply, and the sound stops if the door opener is pressed while ringing. Questions and issues in English are welcome.

The project was developed with the help of the AI assistant Claude (Anthropic) for research, circuit review, firmware and sound synthesis. Measuring, building, testing and decisions were done by the author.

## Klänge

| Nr. | Klang | Hörbeispiel (Simulation) |
|---|---|---|
| 0 | OM mit Klangschale | [simulation-73.wav](docs/klang/simulation-73.wav) |
| 1 | Tempelglocke (Bonshō) | [simulation-74.wav](docs/klang/simulation-74.wav) |
| 2 | Zen-Schale (Rin) | [simulation-76.wav](docs/klang/simulation-76.wav) |
| 3 | OM 432 Hz mit Klangschale | [simulation-87.wav](docs/klang/simulation-87.wav) |

Die Hörbeispiele sind aus dem Firmware-Code berechnet, ohne Filter, Verstärker und Lautsprecher. Am Gerät klingt es je nach Lautsprecher anders. Die Klänge sind synthetisch (mehrere abklingende Sinustöne) und keine Aufnahmen echter Glocken.

Weitere Klänge zum Ausprobieren im Browser: [Klang-Vorschau](https://andreasvoglerstudio.github.io/siedle-ht611-gong/preview/) (97 Varianten, Web Audio, Quelltext in [preview/](preview/)).

**Bedienung:** Ein Tastendruck an der Haus- oder Etagentür spielt den gewählten Klang. Bleibt die Taste gehalten, folgt nach 2 s ein zweiter Durchlauf. Fünfmal kurz drücken innerhalb von 12 s wählt den nächsten Klang, er wird im EEPROM gespeichert und zur Bestätigung gespielt.

## Wichtig vor dem Nachbau

- **Mehrparteienanlage.** Die Sprechanlage versorgt oft mehrere Wohnungen aus einem Netzteil. Ein Fehler kann die Klingel oder den Türöffner der Nachbarn stören. In Mietwohnungen gehört die Anlage meist dem Vermieter, vor einem Eingriff dort nachfragen.
- **Nur am eigenen Gerät geprüft.** Klemmenbelegung, Spannungen und Signale stammen von einem einzelnen HT 611-01 mit Mithörsperre-Modul ZM 611-0. Andere Baujahre und Anlagen können anders verdrahtet sein. Vor dem Anschluss mit dem Multimeter nachmessen (siehe [docs/messungen.md](docs/messungen.md)).
- **Die Beschriftung der Klemmleiste gilt, nicht der Gehäuseaufdruck.** Beide weichen beim untersuchten Gerät voneinander ab.
- **Keine 230 V.** Gearbeitet wird nur an der Kleinspannungsseite im Haustelefon, nie am Netzteil der Anlage.
- **Nachbau auf eigene Verantwortung**, ohne Gewähr (siehe Lizenzen).

## Funktionsweise

- **Versorgung:** Klemme I und c liefern dauerhaft ca. 12,9 V AC. Brückengleichrichter, Pufferelkos (2 × 2200 µF) und ein 78L05 versorgen den ATtiny85 ständig. Beim Drücken des Türöffners bricht diese Spannung kurz ein, die Elkos überbrücken das für den ATtiny.
- **Klingelerkennung:** Das Rufsignal zwischen Klemme 7 und c (ca. 12 V AC) steuert über einen Optokoppler PC123 einen Eingang des ATtiny85 (galvanisch getrennt).
- **Ton:** Der ATtiny85 erzeugt den Klang per PWM (250 kHz Träger), ein RC-Filter glättet, ein LM386 treibt den 8-Ω-Lautsprecher.
- **Strom sparen:** Der Verstärker bekommt nur während des Klingelns Spannung (Schalttransistoren Q1/Q2, Regler L7809CV). In Ruhe schläft der ATtiny.

| | gemessen |
|---|---|
| Ruhestrom | 3,5 mA |
| Strom beim Klingeln | 40 bis 110 mA, je nach Klang |
| zum Vergleich: originaler Siedle-Gong ZGO 611-0 | 10 mA Ruhe, max. 200 mA (Herstellerangabe) |
| zum Vergleich: Rasselwecker | ca. 160 mA (aus den Spulenwerten geschätzt, nicht gemessen) |

## Inhalt

| Ordner | Inhalt |
|---|---|
| [hardware/](hardware/) | Schaltplan (3 Blätter), Platinenplan für Lochrasterplatine 3 × 7 cm, [Stückliste](hardware/stueckliste.md) |
| [firmware/](firmware/) | Quellcode für den ATtiny85 (Arduino/ATTinyCore), Tabellen-Generator, [Anleitung](firmware/README.md) |
| [3d/](3d/) | Druckdateien für Platinen- und Lautsprecherhalter, [Hinweise](3d/README.md) |
| [docs/](docs/) | [Messungen und Strombilanz](docs/messungen.md), Fotos, Video, Klangbeispiele |
| [preview/](preview/) | Klang-Vorschau im Browser |

## Bekannte Grenzen

- Leichtes Rauschen beim Abspielen. Versorgung und Spannung des Verstärkers sind als Ursache unwahrscheinlich, die Ursache ist nicht gefunden.
- Kein Schutz der Versorgung gegen Spannungsspitzen. In Foren werden bis ca. 100 V an Klingelspulen genannt. Der Eingang des Optokopplers ist geschützt, die Versorgung nicht. Eine TVS- oder Z-Diode (ca. 24 V) parallel zu den Pufferelkos wird empfohlen, ist im Prototyp aber nicht eingebaut.
- Wird während des Klingelns der Türöffner gedrückt, reicht der Puffer für den Verstärker nur ca. 0,35 s, der Ton bricht ab. Der ATtiny läuft weiter.
- Nicht gemessen: Dauer eines Tastendrucks, Unterschied zwischen Haustür- und Etagenruf (angenommen: gleich).

## Entstehung

Das Projekt ist im Dialog mit dem KI-Assistenten Claude (Anthropic) entstanden: Recherche, Schaltungsentwurf und -prüfung, Firmware, Klangsynthese und 3D-Halter. Gemessen, gebaut, getestet und entschieden hat der Autor. Rund 2 bis 3 Arbeitstage, verteilt über einen Monat (November bis Dezember 2026).

## Quellen und Dank

- Siedle: [Servicehandbuch PAS 2000-0](https://www.siedle.de/xs_db/DOKUMENT_DB/www/Servicehandbuch/Servicehandbuch.pdf) (Schaltplan HT 611-01 mit ZM 611-0, gedruckte S. 53), [Produktinformation ZGO 611-0](https://www.siedle.com/xs_db/DOKUMENT_DB/www/Produktinformationen/ZGO_611-0_012541_PI.pdf)
- [leonlatsch/HT611-01_ESP32](https://github.com/leonlatsch/HT611-01_ESP32): Anbindung des HT 611-01 an einen ESP32
- Mikrocontroller.net: [Spannung in Siedle HT 611-01](https://www.mikrocontroller.net/topic/254813), [Türklingelsignal abgreifen](https://www.mikrocontroller.net/topic/389383), [Klingel mit 100 Melodien (ATtiny85)](https://www.mikrocontroller.net/topic/120289)
- [Elektrikforum: Anschluss analoger Siedle-Haustelefone](https://www.elektrikforum.de/threads/anschluss-analoge-siedle-tuersprecher-haustelefone-ht611-u-a.7838/)
- [DL8MA: Melodien-Türklingel mit ATtiny85](http://www.dl8ma.de/jugendarbeit/melodienklingel/), [alex-handfest.de: ATtiny85 in Gegensprechanlage](https://www.alex-handfest.de/avr/avr_klingel.html)

Die Firmware ist eigenständig geschrieben, Code aus diesen Quellen wurde nicht übernommen.

## Lizenzen

- Firmware und Skripte (`firmware/`, `preview/`): [MIT](LICENSE)
- Schaltplan, Platinenplan, 3D-Dateien, Dokumentation, Fotos, Video und Klangbeispiele: [CC BY-SA 4.0](LICENSE-docs)

© 2026 Andreas Vogler
