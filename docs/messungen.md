# Messungen und Strombilanz

Alle Werte stammen von einem einzelnen HT 611-01 mit Modul ZM 611-0. Vor dem Nachbau am eigenen Gerät nachmessen.

## Klemmen

Graue Schraubleiste von links nach rechts: **3 – c – 6.1 – I – 7 – 12 – 9 – 11**. Der Aufdruck auf dem Gehäuse weicht davon ab, maßgeblich ist die Beschriftung der Leiste.

- Der Rasselwecker (LW) hängt an Klemme 7. Seine zweite Ader (C) geht auf den Platinenstecker des Moduls ZM 611-0.
- Die Türöffnertaste liegt zwischen 6.1 und I, c und 6.1 sind gebrückt.

## Spannungen (AC, Hörer aufgelegt, Bezug Klemme I)

| Klemme gegen I | Ruhe | Klingeln |
|---|---|---|
| 3 | 0 V | nicht gemessen |
| 12, 9, 11 | 0 V | nicht gemessen |
| c, 6.1, 7 | 12,9 V | nicht gemessen |
| LW | 12,9 V | 0 V |
| C (Platine) | 12,9 V | 12,9 V |

Daraus folgt:

- **Versorgung:** I gegen c, 12,9 V AC dauerhaft. Beim Drücken des Türöffners fällt sie auf 0 V (I–c und I–6.1 gemessen).
- **Rufsignal:** zwischen 7 und c, beim Klingeln ca. 12 V AC (gemessen mit eingebautem Rasselwecker, also unter Last), in Ruhe ca. 0 V.

## Strom des elektronischen Gongs (gemessen)

| Zustand | Strom (Gleichstromseite) |
|---|---|
| Ruhe (ATtiny schläft, Verstärker aus) | 3,5 mA |
| Klingeln mit U2 = L7805CV (5 V am LM386) | 50 bis 90 mA |
| Klingeln mit U2 = L7809CV (9 V am LM386) | 40 bis 110 mA, je nach Klang |

U2 (L7809CV, TO-220, ohne Kühlkörper) wurde beim Klingeln nicht wahrnehmbar warm. Rechnerische Verlustleistung bei 150 mA: (16 V − 9 V) · 0,15 A = 1,05 W, für die kurze Klingeldauer unkritisch.

## Rasselwecker zum Vergleich (geschätzt)

Spule gemessen: L = 53,2 mH, R = 72,7 Ω. Bei 50 Hz und 12 V AC:

| Größe | Rechnung | Ergebnis |
|---|---|---|
| Blindwiderstand | X_L = 2π · 50 Hz · 0,0532 H | 16,7 Ω |
| Scheinwiderstand | Z = √(72,7² + 16,7²) | 74,6 Ω |
| Strom | 12 V / 74,6 Ω | ca. 161 mA |
| Wirkleistung | 0,161² A² · 72,7 Ω | ca. 1,9 W |

Das ist eine Obergrenze: Mit angezogenem Anker steigt die Induktivität, ein Unterbrecherkontakt verringert den mittleren Strom zusätzlich.

## Vergleich

| | Rasselwecker | Elektronischer Gong |
|---|---|---|
| Ruhe | 0 W | ca. 0,06 W (3,5 mA bei ca. 17,6 V inkl. Gleichrichter) |
| Klingeln | ca. 160 mA, ca. 1,9 W | 40 bis 110 mA, ca. 0,7 bis 1,9 W |

Über das Jahr bestimmt beim Gong der Ruhestrom den Verbrauch: 0,06 W · 8760 h ≈ 0,5 kWh. Das Klingeln selbst ist vernachlässigbar (bei zehnmal 3 s pro Tag ca. 6 Wh pro Jahr). Beide bleiben unter den 200 mA, die Siedle für den Original-Gong ZGO 611-0 angibt.
