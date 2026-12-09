#pragma once
// Reine Datenstrukturen (keine Arduino-Abhaengigkeit).

#include <cmath>
#include <cstdint>
#include <ctime>

namespace dash {

// 6 Tage holen, damit nach Mitternacht trotzdem 5 ab heute vorhanden sind.
constexpr int kForecastDays = 6;

struct DayForecast {
  char date[11] = "";  // "YYYY-MM-DD"
  int code = -1;       // WMO-Wettercode
  float tmax = NAN;
  float tmin = NAN;
  int rain = -1;  // Niederschlagswahrscheinlichkeit in %, -1 = unbekannt
  char sunrise[6] = "";  // "HH:MM" Lokalzeit, leer = unbekannt
  char sunset[6] = "";
  float uvMax = NAN;  // UV-Index, Tagesmaximum
};

struct WeatherData {
  bool valid = false;
  float currentTemp = NAN;
  int currentCode = -1;
  DayForecast days[kForecastDays];
};

struct BitcoinData {
  bool valid = false;
  float usd = NAN;
  float chf = NAN;
  float change24h = NAN;  // Prozent
};

// Tages-Schlusskurs (S&P 500, Gold, ...)
struct QuoteData {
  bool valid = false;
  float close = NAN;
  float changePct = NAN;
  time_t closeTime = 0;
};

// Pollenarten von Open-Meteo (CAMS Europa). Reihenfolge = Index in PollenData.
enum class PollenType : uint8_t { Alder, Birch, Grass, Mugwort, Ragweed };
constexpr int kPollenTypes = 5;

// Tagesmaximum der Pollenkonzentration (Koerner/m3) fuer heute, NAN = unbekannt
struct PollenData {
  bool valid = false;
  float dailyMax[kPollenTypes] = {NAN, NAN, NAN, NAN, NAN};
};

// Messwerte des Raumsensors (SCD41)
struct IndoorData {
  bool valid = false;
  uint16_t co2 = 0;           // ppm
  float temperature = NAN;    // °C
  float humidity = NAN;       // % rF
  time_t measuredAt = 0;      // Zeitpunkt der letzten gueltigen Messung
};

// Abfahrten einer OeV-Haltestelle (genug, damit nach Richtungsfilter noch 2 uebrig bleiben)
constexpr int kMaxDepartures = 10;

struct Departure {
  char category[6] = "";      // "B" (Bus), "T" (Tram), "S", "IR", ...
  char line[8] = "";          // "34"
  char destination[48] = "";  // "Zollikofen, Hirzenfeld"
  time_t scheduled = 0;       // planmaessige Abfahrt (Unix-Zeit)
  int delayMin = 0;           // Verspaetung in Minuten
};

struct TransitData {
  bool valid = false;
  int count = 0;
  Departure departures[kMaxDepartures];
};

}  // namespace dash
