# E-Ink Dashboard (ESP32 + 7.5" HINK-E075A07)

Zeigt auf einem 880×528 E-Ink-Display (schwarz/weiss/rot):

- Uhrzeit (alle 5 Minuten aktualisiert) und Datum auf Deutsch
- Aktuelles Wetter und 5-Tage-Prognose für Bern ([Open-Meteo](https://open-meteo.com), kein API-Key)
- Bitcoin in USD/CHF mit 24h-Änderung ([CoinGecko](https://www.coingecko.com), kein API-Key)
- S&P 500: Schlusskurs des letzten Handelstags mit Tagesänderung (Yahoo Finance)
- Gold: Schlusskurs des letzten Handelstags in USD pro Unze, Gold-Future `GC=F` (Yahoo Finance)


## Hardware

- 7.5" e-Paper **HINK-E075A07-A0** (880×528, schwarz/weiss/rot, Controller SSD1677,
  kompatibel zu Good Display GDEH075Z90 → GxEPD2-Treiber `GxEPD2_750c_Z90`)
- Waveshare e-Paper ESP32 Driver Board (Pins sind im Code fest eingestellt)
- USB-Netzteil

Auf dem Treiberboard gibt es einen Schalter **A/B** ("Display Config"). Bleibt das
Display leer, stell ihn auf die andere Position und starte das Board neu (Reset-Taste).

## Einrichten

1. [PlatformIO](https://platformio.org/install/ide?install=vscode) installieren
   (am einfachsten als VS-Code-Erweiterung).
2. In `include/secrets.h` die WLAN-Daten eintragen (die Datei ist in `.gitignore`).
3. Ort, Intervalle usw. bei Bedarf in `include/config.h` anpassen.
4. Board per USB anschliessen, dann:
   ```bash
   .venv/bin/pio run -t upload
   .venv/bin/pio device monitor   # Log-Ausgabe ansehen
   ```

## Verhalten

- Das Display wird alle 5 Minuten neu gezeichnet (zur vollen 5-Minuten-Marke,
  einstellbar mit `DISPLAY_INTERVAL_MIN` in `config.h`). 3-Farben-Displays können
  keinen schnellen Teil-Refresh: Jedes Update dauert etwa 15–20 Sekunden und flackert.
  Der Hersteller empfiehlt mindestens 3 Minuten Abstand zwischen zwei Updates.
- Zwischen den Updates werden die Daten geholt: Wetter alle 30 Min., Bitcoin alle
  10 Min., S&P 500 und Gold alle 30 Min.
- Schlägt ein Abruf fehl, bleiben die letzten Werte stehen und es wird jede Minute neu
  versucht. Unten rechts steht der Zeitpunkt des letzten erfolgreichen Abrufs.
- Während des US-Handels (15:30–22:00 Schweizer Zeit) zeigt der S&P 500 weiterhin den
  Schlusskurs des Vortags, nicht den Live-Kurs.
- Rot (`ACCENT` in `main.cpp`) wird für Trennlinien und Überschriften verwendet.
