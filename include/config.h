#pragma once

// ---------- Ort fuer das Wetter ----------
#define LOCATION_NAME "Bern"
#define LATITUDE      46.9480
#define LONGITUDE     7.4474

// ---------- Zeit ----------
// Zeitzone Schweiz inkl. Sommerzeit
#define TZ_INFO     "CET-1CEST,M3.5.0,M10.5.0/3"
#define NTP_SERVER1 "ch.pool.ntp.org"
#define NTP_SERVER2 "pool.ntp.org"

// ---------- Update-Intervalle (Minuten) ----------
#define WEATHER_INTERVAL_MIN 30
#define BTC_INTERVAL_MIN     10
#define SPX_INTERVAL_MIN     30
#define GOLD_INTERVAL_MIN    30
#define POLLEN_INTERVAL_MIN  60
// OeV: alle 3 Min. (= 480 Abfragen/Tag, transport.opendata.ch erlaubt deutlich mehr)
#define TRANSIT_INTERVAL_MIN 3

// ---------- OeV-Haltestelle ----------
// Nummer ermitteln: https://transport.opendata.ch/v1/locations?query=<Name>
#define TRANSIT_STATION_ID   "8589048"        // Zollikofen, Geisshubel
#define TRANSIT_STRIP_PREFIX "Zollikofen, "   // wird vom Ziel entfernt
#define TRANSIT_WALK_MIN     2                // Abfahrten in weniger Minuten ausblenden
// Richtung: nur Fahrten, deren Ziel oder Haltestellenliste diesen Text enthaelt
// ("" = alle Richtungen). Abends fahren die Busse ueber Unterzollikofen bis Bern.
#define TRANSIT_VIA          "Unterzollikofen"

// Display-Update alle X Minuten. Das 3-Farben-Display braucht pro Update ~15-20 s
// und flackert dabei; der Hersteller empfiehlt mindestens 3 Minuten Abstand.
#define DISPLAY_INTERVAL_MIN 5

// ---------- Raumsensor SCD41 (I2C) ----------
#define I2C_SDA_PIN          21
#define I2C_SCL_PIN          22
// Hoehe ueber Meer (Zollikofen) fuer die Druckkompensation der CO2-Messung
#define SCD41_ALTITUDE_M     560
// Eigenerwaermung, die der Sensor von der Temperatur abzieht (Werkseinstellung 4 °C).
// Nach dem Einbau gegen ein Referenzthermometer abgleichen: zeigt das Display 1 °C zu viel,
// den Wert um 1 erhoehen.
#define SCD41_TEMP_OFFSET_C  4.0f

// ---------- WLAN ----------
// Sendeleistung. Niedriger = weniger Stromspitzen (hilft bei "Brownout"-Resets),
// hoeher = mehr Reichweite. Moeglich z.B.: WIFI_POWER_8_5dBm, WIFI_POWER_11dBm,
// WIFI_POWER_15dBm, WIFI_POWER_19_5dBm (Maximum)
#define WIFI_TX_POWER WIFI_POWER_8_5dBm
