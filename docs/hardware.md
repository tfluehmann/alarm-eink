# Hardware

Verbaut ist der **Grundausbau**: ESP32-Board mit E-Paper, Stromversorgung über USB und ein
CO₂-/Temperatur-/Feuchtesensor. Eine **Displaybeleuchtung** ist fertig geplant und geprüft,
aber **nicht verbaut** (siehe [Option: Displaybeleuchtung](#option-displaybeleuchtung-nicht-verbaut)).

Verdrahtungspläne werden mit [WireViz](https://github.com/wireviz/WireViz) aus YAML erzeugt:
`.venv/bin/wireviz docs/wiring.yml docs/wiring-power.yml docs/wiring-signals.yml`

## Grundausbau (verbaut)

**Verdrahtungsplan:** [wiring.svg](wiring.svg) (Quelle: `wiring.yml`)

### Bauteile

| Ref | Teil | Bemerkung |
|---|---|---|
| U1 | Waveshare e-Paper ESP32 Driver Board (ESP32-WROOM-32, CP2102, AMS1117-3.3, Micro-USB) | Strom und Flashen über Micro-USB; zweite, frei nutzbare LED „LED“ auf der Oberseite |
| DSP | E-Paper HINK-E075A07-A0, 7.5", 880 × 528, schwarz/weiss/rot | über 24-Pin-Flachbandkabel an U1 |
| U2 | DFRobot Gravity I2C SCD41 Infrared CO2 Sensor (SEN0536) | Sensirion SCD41: CO₂ / Temperatur / Feuchte, I²C 0x62, 3.3–5 V, 32 × 27 mm, 4 Befestigungslöcher |
| W10 | Gravity-4P-Kabel (liegt dem Sensor bei) | Gravity-Stecker (JST PH 2.0 mm) → 4 einzelne Dupont-Buchsen, kein Löten |
| PS0 | USB-Ladegerät 5 V, mind. 1 A, mit kurzem, gutem Kabel | dünne/lange Kabel verursachten Brownout-Resets |

**Bezugsquelle:** [Digitec – DFRobot Gravity I2C SCD41 (Art. 46268373)](https://www.digitec.ch/en/s1/product/dfrobot-gravity-i2c-scd41-infrarot-co2-sensor-single-board-computer-kits-46268373) (Kabel im Lieferumfang).
**Gleichwertige Alternative:** Adafruit SCD-41 (5190) mit Kabel Adafruit 4397 bzw. SparkFun
CAB-14988 (STEMMA QT → Dupont-Buchsen); dann gilt die Qwiic-Belegung (schwarz GND, rot 3V3,
blau SDA, gelb SCL). Gleicher Sensorchip, die Software ist identisch.

### Anschluss

| SCD41 (Beschriftung auf der Sensorplatine) | Board U1 (gezählt vom Ende gegenüber USB) |
|---|---|
| VCC | obere Leiste, Stift 1 (**3V3**, nicht 5V) |
| GND | untere Leiste, Stift 1 (GND) |
| SCL | untere Leiste, Stift 3 (GPIO 22) |
| SDA | untere Leiste, Stift 6 (GPIO 21) |

Jede Ader vom Gravity-Stecker aus verfolgen und **nach der Beschriftung auf der Platine**
anschliessen (SDA, SCL, GND, VCC von oben nach unten), nicht nach der Aderfarbe: Die Farben des
DFRobot-Kabels sind nicht dokumentiert. Den Sensor mit 3.3 V versorgen; den I²C-Pegel gibt DFRobot
nicht an, an 3.3 V ist er für den ESP32 in jedem Fall sicher.

**Nie anschliessen:** EN (oben 2), SD0–SD3, CMD, CLK (interner Flash), P12 (Strapping-Pin für
die Flash-Spannung). Vom Display belegt: GPIO 13, 14, 15, 25, 26, 27.
**Frei für Erweiterungen:** GPIO 4, 16, 17, 18, 19, 23, 32, 33.

### Inbetriebnahme (9.12.2026)
Angeschlossen wie oben; I²C-Scan findet genau ein Gerät an 0x62, Seriennummer mit gültiger CRC.
Erste Werte im Betrieb: ~530 ppm, 21–22 °C, 42–44 %. Die Firmware setzt beim Start die Höhe
(`SCD41_ALTITUDE_M`, 560 m) und den Temperatur-Offset (`SCD41_TEMP_OFFSET_C`, Werkswert 4 °C).
Nach dem Einbau: Offset gegen ein Referenzthermometer abgleichen (zeigt das Display 1 °C zu viel,
den Wert um 1 erhöhen). Die automatische CO₂-Kalibrierung braucht etwa wöchentlich frische Luft.

### 3.3-V-Regler: AMS1117-3.3 (geklärt)
Auf dem Board sitzt ein **AMS1117-3.3** (SOT-223 neben der 5V-Stiftleiste, Beschriftung auf
Foto vom 22.11.2026 abgelesen), nicht der RT9193 aus dem offiziellen Schaltplan.
- **Strom:** bis 1 A. WLAN-Spitzen (~0.4 A) und SCD41-Spitzen (bis 205 mA) sind kein Problem;
  der SCD41 läuft direkt am 3V3-Pin.
- **Spannungsreserve:** Der AMS1117 braucht ~1.1–1.3 V über der Ausgangsspannung, dazu kommt die
  Schottky-Diode hinter der USB-Buchse (~0.3–0.4 V). Unter Last müssen am USB-Stecker daher
  mindestens **~4.8 V** ankommen. Ein dünnes oder langes USB-Kabel unterschreitet das bei
  WLAN-Spitzen — das war die Ursache der Brownout-Resets bei der ersten Inbetriebnahme.
  → Kurzes, gutes Kabel und ein ordentliches Ladegerät verwenden.
- Den Sensor **nicht an 5 V** hängen: Liegen die I²C-Pull-ups an der Versorgung, hätten SDA/SCL
  5 V (der ESP32 verträgt max. 3.6 V).

### Gehäuse und Montage
- **Kurzschlussgefahr durch die langen Stifte unter U1** (das Board hat keine Befestigungslöcher):
  Board in eine Holz- oder 3D-Druck-Mulde setzen und mit Bändern oder Schrauben fixieren (nicht
  kleben). Freie Stifte mit Kapton abdecken, krumme Stifte richten, kein Metall in der Nähe.
- Dupont-Buchsen auf den Stiften mit etwas Heisskleber oder Kapton gegen Abrutschen sichern.
- **SCD41** in einer belüfteten Ecke (Schlitze auf zwei Seiten), mehrere cm vom Board entfernt und
  wenn möglich durch eine Holzwand getrennt (das Board erwärmt sich durch WLAN). Temperatur-Offset
  nach ~1 h Betrieb gegen ein Referenzthermometer kalibrieren. Die automatische Kalibrierung
  braucht etwa wöchentlich frische Luft (Lüften genügt).
- Sensor über seine **vier Befestigungslöcher** (ca. M3) mit kleinen Holzschrauben und etwas
  Abstand (Unterlegscheiben/Abstandshalter) befestigen, damit Luft auch von unten an den Sensor kommt.
- USB-Kabel am Gehäuseeingang zugentlasten. Micro-USB-Buchse und BOOT-Taste erreichbar lassen
  (Rückwand verschrauben), damit im Notfall per USB geflasht werden kann.
- Flachbandkabel zum Display: kein Knick, Verriegelung zu, mit Kapton entlasten.

## Option: Displaybeleuchtung (nicht verbaut)

Geprüfter Entwurf für eine spätere Erweiterung (Review durch drei unabhängige Prüfungen:
Stromversorgung, Signale/Schnittstellen, Sicherheit/Montage). Wird die Beleuchtung verbaut,
ersetzt sie die USB-Versorgung des Grundausbaus durch ein separates 5-V-Netzteil.

Der Entwurf geht vom Adafruit SCD-41 mit zwei STEMMA-QT-Anschlüssen aus (Lichtsensor wird
durchgeschleift). Der verbaute DFRobot-Sensor hat nur **einen** Anschluss: Der VEML7700 bräuchte
dann eine eigene Verbindung zu 3V3/GND/SDA/SCL (I²C-Leitungen parallel; z. B. Qwiic-Kabel 4397
an freie Stifte bzw. kleine Verteilerplatine). Adressen kollidieren nicht (0x62 / 0x10).

**Verdrahtungspläne:**
- [Blatt 1 – Stromversorgung und Beleuchtung](wiring-power.svg) (Quelle: `wiring-power.yml`)
- [Blatt 2 – Signale und Sensoren](wiring-signals.svg) (Quelle: `wiring-signals.yml`)

### Ziel der Option

Ein 5-V-Netzteil versorgt getrennt abgesichert (a) das ESP32-Board und (b) zwei warmweisse
5-V-COB-Streifen (oben und unten im Holzrahmen versenkt, je ca. 17 cm), die das E-Paper von
vorne beleuchten. Gedimmt per PWM, gesteuert über einen Umgebungslichtsensor. Dazu ein
CO₂-/Temperatur-/Feuchtesensor. Kein Löten. Firmware-Updates später per WLAN (OTA).

### Bauteile

| Ref | Teil | Daten / Bemerkung |
|---|---|---|
| PS1 | Mean Well GST18E05-P1J (Alt.: Bel SWI18-5-E-P5) | 5 V ±5 % / 3 A, Eurostecker, Hohlstecker 2.1 × 5.5 mm Mitte +, Überlast: Hiccup |
| J1 | Adafruit 368 | Hohlbuchse → Schraubklemmen |
| X1, X2, X2B | Wago 221-415 (3 ×) | +5V-Schiene, GND-Schienen A und B (gebrückt) |
| X3, X4, X5 | Wago 221-413 (3 ×) | 5V ESP-Zweig, 5V LED-Zweig, LED-Plus-Verteiler |
| F1 | Bourns MF-R075 | PTC 0.75 A hold / 1.5 A trip, Zweig ESP32 (max. ~0.2 V Abfall) |
| F2 | Bourns **MF-R110** | PTC 1.1 A hold / 2.2 A trip, Zweig LED (MF-R160 wäre grösser als die Netzteil-Überlastgrenze) |
| C1, C2 | Panasonic EEU-FR1C102 (2 ×) | 1000 µF / 16 V; C1 vor Q1 (LED), C2 am ESP-Zweig |
| U1 | Waveshare e-Paper ESP32 Driver Board (CP2102, Micro-USB) | Diode D3 (B5819W) zwischen USB-VBUS und 5V-Pin |
| U2 | Adafruit SCD-41 (5190) | CO₂/T/RH, I²C 0x62, Spitze 175–205 mA @ 3.3 V |
| U3 | Adafruit VEML7700 (4162) | Umgebungslicht, I²C 0x10 |
| Q1 | DFRobot DFR0457 | **High-Side** P-MOSFET, Klemmen VIN / GND / VOUT, Signal über Optokoppler, aus beim Booten, PWM ≤ 1 kHz |
| W2 | Dupont-Kabel Buchse → offenes Ende, **22–24 AWG** (2 ×) | 5V/GND zum Board, direkt in Wago (28-AWG-Kabel sind zu dünn für Wago/Schraubklemmen) |
| W9 | Adafruit 3894 | JST PH 3-Pin → Dupont-Buchsen (Signal Q1) |
| W10 | Adafruit 4397 | STEMMA QT → Dupont-Buchsen (rot 3V3, schwarz GND, blau SDA, gelb SCL) |
| W11 | Adafruit 4210 | STEMMA QT ↔ STEMMA QT 100 mm |
| LED1/2 | 5-V-COB 3000 K, CRI ≥ 90, 8 mm, ~8 W/m | 2 × 17 cm ≈ 2.7 W ≈ 0.55 A, Schneidklemmen |
| – | Litze 0.5 mm² rot/schwarz | Verteilung und LED-Zuleitungen |

**Strombudget (5 V):** ESP32-Board 50–150 mA (Spitzen bis ~0.4 A), LED 0.55 A → ~1.1 A
von 3 A. Einschaltstrom von C1/C2 unkritisch (Netzteil fährt in 30 ms hoch → ~0.17 A).

### Pin-Belegung U1 (gezählt vom Ende gegenüber dem USB-Stecker)

| Stift | Funktion | Verbunden mit |
|---|---|---|
| oben 1 | 3V3 | W10 rot (Sensoren) |
| oben 7 | GPIO 32 | Q1 Signal (PWM) |
| oben 14 | GND | GND-Schiene (Stromversorgung) |
| oben 19 | 5V | 5V ESP-Zweig (nach F1) |
| unten 1 | GND | W10 schwarz (Sensoren) |
| unten 3 | GPIO 22 | SCL |
| unten 6 | GPIO 21 | SDA |
| unten 7 | GND | Q1 Signal-GND |

**Nie anschliessen:** EN (oben 2), SD0–SD3, CMD, CLK (interner Flash), P12 (Strapping-Pin für
die Flash-Spannung). Display über FPC: GPIO 13, 14, 15, 25, 26, 27.

### Erkenntnisse aus der Prüfung

#### Korrigiert
- **Q1 ist ein High-Side-Schalter** mit nur drei Leistungsklemmen (VIN, GND, VOUT). Streifen
  zwischen VOUT und GND; Rückleiter direkt auf die GND-Schiene. VCC am Signalstecker ist auf dem
  Modul nicht angeschlossen und bleibt frei; Signal-GND ist nötig (Optokoppler-LED, ~5 mA).
- **F2 kleiner** (MF-R110 statt MF-R160), damit bei einem Kurzschluss im LED-Zweig die Sicherung
  auslöst und nicht das ganze Netzteil (inkl. ESP32) in den Hiccup-Modus geht.
- **C2 zusätzlich** am ESP-Zweig (dämpft Spannungsspitzen beim Anstecken, puffert WLAN-Spitzen).
- **22–24-AWG-Kabel** statt halbierter 28-AWG-Jumper zum Board; Lüsterklemme entfällt.

#### USB und Netzteil
U1 hat eine Schottky-Diode zwischen USB-VBUS und dem 5V-Pin.
- **Netzteil eingesteckt + USB am Laptop: unkritisch** (Diode sperrt).
- **Nur USB, Netzteil ausgesteckt: vermeiden.** Dann speist der Laptop über die Diode die ganze
  5-V-Verteilung (C1, LED-Zweig). Zum Flashen per USB deshalb das Netzteil eingesteckt lassen
  oder das 5V-Kabel am Board abziehen. Normalfall später: Updates per WLAN (OTA).
- Vor dem Verlassen darauf: Diode mit Multimeter (Diodentest) zwischen USB-VBUS und 5V-Pin prüfen.

#### 3.3-V-Regler
Auf dem Board sitzt ein AMS1117-3.3 (1 A, siehe Grundausbau): Strom reicht für Sensoren und WLAN.
**Knapp ist aber die Spannung:** Netzteil min. 4.75 V, minus F1 (bis 0.2 V) und Leitungen ergibt
am 5V-Pin ~4.5 V, der AMS1117 braucht ~4.4–4.6 V. Deshalb F1 nicht kleiner als MF-R075 wählen,
die Leitung zum Board kurz halten und C2 einbauen. Unter Last am 5V-Pin nachmessen (Ziel ≥ 4.6 V).
- **Nie** die STEMMA-QT-Kette mit 5 V versorgen: Die Pull-ups des VEML7700 hängen an V+, die
  I²C-Leitungen lägen dann bei 5 V (ESP32 verträgt max. 3.6 V).

#### Dimmen
Q1 schaltet langsam (Ein 20 µs / Aus 50 µs, Gate über 33 kΩ). Bei 500 Hz sind sehr tiefe
Helligkeiten (< 2–5 %) grob, und 500 Hz kann auf Handykameras flimmern. Für die Displaybeleuchtung
reicht das in der Regel. Falls nicht: Ein Low-Side-N-MOSFET-Modul ohne Optokoppler (Logikpegel,
≥ 20 kHz) erlaubt flimmerfreies, feines Dimmen.

#### Sensoren
- **VEML7700** darf das eigene LED-Licht nicht sehen (sonst Regelschleife): zum Raum gerichtet,
  hinter kleinem Fenster mit schwarzem Tubus, weg von Streifen und Displayfläche. In der Software:
  starke Glättung, Hysterese, langsame Helligkeitsänderung; Anteil des Streifens ggf. einkalibrieren.
- **SCD41** in eigener Kammer mit Lüftungsschlitzen auf zwei Seiten, durch eine Holzwand von
  ESP32 und Regler getrennt, nicht über der unteren LED-Nut. Temperatur-Offset nach ~1 h
  Betrieb gegen ein Referenzthermometer kalibrieren.
- Die grünen Power-LEDs auf U2/U3 (und L1 auf Q1) können stören: abkleben oder Brücke SJ3 (SCD-41)
  bzw. SJ1 (VEML7700) durchtrennen (nur schneiden, kein Löten).
- I²C: Pull-ups zusammen ~3.2 kΩ an 3.3 V, Adressen 0x62/0x10 ohne Konflikt, Takt 100 kHz.

#### Sicherheit und Montage
- Im Gehäuse nur Schutzkleinspannung (5 V), das Netzteil bleibt aussen. Kein Brandrisiko bei
  diesen Leistungen; die echten Risiken sind mechanisch.
- **Kurzschlussgefahr durch die langen Stifte unter U1** (Board ohne Befestigungslöcher): Board in
  eine Holz- oder 3D-Druck-Mulde setzen, mit Bändern/Schrauben fixieren (nicht kleben), freie
  Stifte mit Kapton abdecken, krumme Stifte richten, **kein Alu-Band in der Nähe von U1**.
- COB-Streifen in **Alu-U-Profile mit Diffusor** statt direkt ins Holz (Wärme, Klebstoff löst sich
  sonst); Helligkeit auf ~50–60 % begrenzen; Test: 30 min bei 100 %, Streifen < ~50 °C.
- Schneidklemmen der Streifen: nur an markierten Schnittstellen, Polarität prüfen, Kabel 1–2 cm
  nach der Klemme fixieren (Zugentlastung), nach Dauertest Wackel- und Wärmetest.
- Wago, PTCs, Q1 und Sensoren fest montieren (Wago-Träger, Nylon-Abstandshalter,
  Kabelbinder-Sockel). PTCs mit ~1 cm Bein zur Klemme und nicht am Holz (ausgelöst ~100 °C).
- J1 und Netzteilkabel zugentlasten. Optional Inline-Schalter im Netzteilkabel.
- Polarität an X1/X2 mit Multimeter messen, **bevor** etwas angeschlossen wird. Elko: Streifen = Minus.
- Rückwand verschrauben; USB-Buchse und BOOT-Taste von U1 erreichbar lassen (Notfall-Flashen).
- Flachbandkabel zum Display: kein Knick, Verriegelung zu, mit Kapton entlasten.

### Prüfliste vor dem Schliessen
1. Polarität an X1/X2 messen (ohne Last).
2. Diode USB-VBUS ↔ 5V-Pin prüfen.
3. LED 30 min bei 100 %: Temperatur von Streifen und Schneidklemmen.
4. Zugtest an allen Wago- und Schraubklemmen.
5. Nichts berührt die Stifte von U1.
6. VEML7700 mit LED aus/an vergleichen (Lichtleck).
7. SCD41-Temperatur nach 1 h gegen Referenz kalibrieren.
8. Ein OTA-Update bei geschlossenem Gehäuse.
