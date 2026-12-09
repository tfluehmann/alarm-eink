# E-Ink Dashboard (ESP32 + 7.5" HINK-E075A07)

Zeigt auf einem 880×528 E-Ink-Display (schwarz/weiss/rot):

- Uhrzeit (alle 5 Minuten aktualisiert) und kurzes Datum auf Deutsch („Sa. 21. Nov 26“)
- Aktuelles Wetter und 5-Tage-Prognose für Bern ([Open-Meteo](https://open-meteo.com), kein API-Key)
- Bitcoin in USD/CHF mit 24h-Änderung ([CoinGecko](https://www.coingecko.com), kein API-Key)
- S&P 500: Schlusskurs des letzten Handelstags mit Tagesänderung (Yahoo Finance)
- Gold: Schlusskurs des letzten Handelstags in USD pro Unze, Gold-Future `GC=F` (Yahoo Finance)
- Sonnenauf- und -untergang sowie UV-Index (Tagesmaximum) für heute (Open-Meteo)
- Pollenflug: stärkste Pollenart des Tages mit Stufe, z.B. „Birke stark“
  ([Open-Meteo Air Quality](https://open-meteo.com/en/docs/air-quality-api), Erle, Birke,
  Gräser, Beifuss, Ambrosia)
- Die nächsten 2 ÖV-Abfahrten ab Zollikofen, Geisshubel Richtung Unterzollikofen mit Verspätung,
  in der linken Spalte unter Uhr, Datum und aktuellem Wetter (Linie, Ziel, direkt dahinter die Abfahrtszeit)
  ([transport.opendata.ch](https://transport.opendata.ch), kein API-Key)
- Raumklima oben in der Mitte, beschriftet: CO₂ in grossen Ziffern mit Bewertung
  (< 1000 ppm „gut“, bis 2000 „lüften“, sonst „schlecht“), Temperatur und Feuchte vom Sensor SCD41 (DFRobot SEN0536, I²C an GPIO 21/22).
  Ausgelesen alle 30–60 s, ohne WLAN; Werte älter als 10 Minuten werden als „-“ gezeigt.
  Höhe über Meer und Temperatur-Offset in `config.h` (`SCD41_ALTITUDE_M`, `SCD41_TEMP_OFFSET_C`).


## Hardware

- 7.5" e-Paper **HINK-E075A07-A0** (880×528, schwarz/weiss/rot, Controller SSD1677,
  kompatibel zu Good Display GDEH075Z90 → GxEPD2-Treiber `GxEPD2_750c_Z90`)
- Waveshare e-Paper ESP32 Driver Board (Pins sind im Code fest eingestellt)
- USB-Netzteil
- CO₂-/Temperatur-/Feuchtesensor SCD41 (DFRobot SEN0536, I²C an GPIO 21/22)

Details, Verdrahtungspläne und eine geprüfte, optionale Displaybeleuchtung:
[docs/hardware.md](docs/hardware.md).

Auf dem Treiberboard gibt es einen Schalter **A/B** ("Display Config"). Bleibt das
Display leer, stell ihn auf die andere Position und starte das Board neu (Reset-Taste).

## Einrichten

1. [PlatformIO](https://platformio.org/install/ide?install=vscode) installieren
   (am einfachsten als VS-Code-Erweiterung).
2. `include/secrets.example.h` nach `include/secrets.h` kopieren und dort die WLAN-Daten
   eintragen (`secrets.h` ist in `.gitignore`).
3. Ort, Intervalle usw. bei Bedarf in `include/config.h` anpassen.
4. Board per USB anschliessen, dann:
   ```bash
   .venv/bin/pio run -e esp32dev -t upload
   .venv/bin/pio device monitor   # Log-Ausgabe ansehen
   ```

## Verhalten

- Das Display wird alle 5 Minuten neu gezeichnet (zur vollen 5-Minuten-Marke,
  einstellbar mit `DISPLAY_INTERVAL_MIN` in `config.h`). 3-Farben-Displays können
  keinen schnellen Teil-Refresh: Jedes Update dauert etwa 15–20 Sekunden und flackert.
  Der Hersteller empfiehlt mindestens 3 Minuten Abstand zwischen zwei Updates.
- Zwischen den Updates werden die Daten geholt (in der Mitte der Minute, Sekunde 20–49,
  eine Quelle pro Durchlauf): Wetter alle 30 Min., Bitcoin alle 10 Min., S&P 500 und
  Gold alle 30 Min., Pollen alle 60 Min., ÖV alle 3 Min. Das WLAN wird nur aufgebaut, wenn wirklich ein Abruf fällig ist.
- Schlägt ein Abruf fehl, bleiben die letzten Werte stehen und es wird jede Minute neu
  versucht. Unten rechts steht der Zeitpunkt des letzten erfolgreichen Abrufs.
- Beim Start wird bis zu 10 Sekunden auf die NTP-Zeit gewartet und dann alles geholt.
  Ohne gültige Uhrzeit werden Wetter und Bitcoin trotzdem angezeigt (aber jede Minute neu
  geholt und ohne Zeitstempel unten rechts); S&P 500 und Gold warten auf die Uhrzeit, weil
  sich sonst der laufende Handelstag nicht erkennen lässt. Sobald die Zeit bekannt ist,
  wird sofort neu gezeichnet und alles neu geholt.
- Fehlt in einer Antwort ein einzelner Wert (z.B. CHF-Kurs, Tagestemperatur), steht „-“.
- Während des US-Handels (15:30–22:00 Schweizer Zeit) zeigt der S&P 500 weiterhin den
  Schlusskurs des Vortags, nicht den Live-Kurs.
- ÖV: Angezeigt wird die planmässige Abfahrtszeit plus Verspätung („18:55 +2'“), nicht
  „in X Min.“, weil das Bild bis zu 5 Minuten stehen bleibt. Abfahrten, die in weniger
  als `TRANSIT_WALK_MIN` (2) Minuten fahren, werden beim Zeichnen ausgeblendet. Vom Ziel
  wird `TRANSIT_STRIP_PREFIX` („Zollikofen, “) entfernt; ist es zu lang, wird nur der Teil
  vor dem Komma gezeigt („Unterzollikofen“).
- Richtung: Es werden nur Fahrten gezeigt, deren Ziel oder Haltestellenliste
  `TRANSIT_VIA` („Unterzollikofen“) enthält. So sind auch die Abendbusse dabei, die über
  Unterzollikofen bis „Bern, Bahnhof“ fahren. `""` zeigt alle Richtungen. Andere Haltestelle: Nummer über
  `https://transport.opendata.ch/v1/locations?query=<Name>` suchen und in `config.h`
  bei `TRANSIT_STATION_ID` eintragen.
- Pollen: Die Stufen (schwach/mässig/stark/sehr stark) sind je Pollenart verschieden und
  an die Skalen von MeteoSchweiz angelehnt (`core/Exposure.cpp`). Ausserhalb der Saison
  steht „keine“.
- Rot (`Color::Accent`, umgesetzt in `src/platform/GxEpdCanvas.cpp`) wird nur für
  Trennlinien, Überschriften und ÖV-Liniennummern verwendet.

## Architektur

Der Code ist in eine hardwareunabhängige Bibliothek und eine dünne Geräteschicht getrennt:

```
lib/dashboard/src/          läuft auf ESP32 und PC (keine Arduino-Abhängigkeit)
  core/   Models, Format (59'931.20), CivilDate, GermanText, WeatherCode,
          Forecast (Heute/Morgen/"Mo 23.11."), Scheduling (Abruf-/Display-Takt),
          YahooClose (Schlusskurs des letzten abgeschlossenen Handelstags),
          Exposure (UV-/Pollen-/CO₂-Stufen), Transit (Auswahl/Beschriftung der Abfahrten),
          Scd41Protocol (Befehle, CRC, Umrechnung des Raumsensors),
          IClock, ISleeper, StatusSources (INetworkStatus, IDataFreshness)
  data/   Interfaces IHttpClient, INetwork, IDataProvider, IFetcher, II2cBus, ILogger;
          Parsers (Open-Meteo, CoinGecko, Yahoo, Pollen, ÖV, inkl. JSON-Filter), Providers,
          FetchCoordinator (Web, nur mit WLAN), Scd41Sensor (lokal, ohne WLAN),
          FetcherGroup (fasst beide fuer den Ablauf zusammen)
  ui/     ICanvas (Zeichenfläche), IDisplay, Widgets (Uhr, Sonne/UV/Pollen, Kurse, ÖV,
          Raum, Prognose, Status),
          WeatherIcons, Screen, Layout
  app/    Dashboard: Ablauf von setup()/loop() (Start, Zeichnen, Abrufen)
src/
  platform/  ESP32-Adapter: Esp32HttpClient (WiFiClientSecure/HTTPClient),
             Esp32Network (WLAN, reduzierte Sendeleistung), SystemClock (NTP),
             GxEpdCanvas (GxEPD2 + U8g2), EpaperPanel (Pins, SPI, Seitenpuffer),
             Esp32I2cBus (Wire), ArduinoSleeper (delay)
  main.cpp   verdrahtet alles (Composition Root); setup()/loop() rufen nur
             dashboard.start() bzw. dashboard.tick() auf
```

- Die Logik hängt nur von Interfaces ab (HTTP, Netzwerk, Uhr, Zeichenfläche) und lässt
  sich deshalb auf dem PC mit Fakes testen.
- Jede Datenquelle ist ein `IDataProvider`, jeder Bildschirmbereich ein `IWidget`.
  Ein weiterer Kurs braucht nur zwei neue Objekte in `main.cpp`, z.B.:
  ```cpp
  static YahooQuoteProvider silver(http, logger, "SI%3DF", "Silber", 30);
  static QuoteWidget silverWidget(silver.data(), layout::marketBlockY(1), "Silber (Unze)", "$ ");
  // in setup(): fetcher.add(silver); screen.add(silverWidget);
  ```
  Die rechte Spalte hat Platz für genau drei Kurs-Blöcke (`layout::kMarketBlocks`). Ein
  zusätzlicher, vierter Block braucht Änderungen am Layout
  (`ui/Layout.h`), ein Austausch nicht.

## Tests

Die Unit-Tests laufen auf dem PC (PlatformIO-Umgebung `native`, Testframework Unity)
und brauchen kein Board:

```bash
.venv/bin/pio test -e native      # Unit-Tests auf dem PC
.venv/bin/pio run -e esp32dev     # Firmware bauen
```

- `test/test_core`: Zahlenformat, Kalender/Wochentage, deutsche Texte, Wettercodes,
  Wahl des ersten Prognose-Tags (auch nach Mitternacht/Jahreswechsel), Abruf- und
  Display-Zeitplan, Yahoo-Logik (während des Handels, nach Börsenschluss, Wochenende),
  UV- und Pollen-Stufen, Auswahl der erreichbaren ÖV-Abfahrten
- `test/test_data`: Parser mit realistischen JSON-Antworten (inkl. `null`-Kursen,
  fehlenden Feldern, Fehlerantworten, HTTP-Fehlern, abgeschnittenem JSON), Datenquellen
  mit Fake-HTTP-Client (inkl. JSON-Filter), FetchCoordinator (eine Quelle pro Aufruf,
  WLAN nur bei Bedarf, kein Zeitstempel ohne gültige Uhrzeit)
- `test/test_app`: Ablauf mit Fake-Uhr/-Anzeige: Warten auf NTP beim Start, erstes
  Bild, sofortiges Neuzeichnen sobald die Zeit gültig ist (auch wenn NTP während des
  ersten Refreshs kommt), 5-Minuten-Takt, Abrufe nur in Sekunde 20–49
- `test/test_ui`: Layout der Widgets über eine aufzeichnende Fake-Zeichenfläche
  (z.B. "keine Daten", Rot nur für Überschriften und Linien, Icons, ÖV-Ziel kürzen ohne
  Umlaute zu zerschneiden, Sonne/UV nicht vom Vortag)
- `test/support`: gemeinsame Fakes und JSON-Fixtures
- Die Tests werden mit `-Wall -Wextra -Werror` gebaut.
