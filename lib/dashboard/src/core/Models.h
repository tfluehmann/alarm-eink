#pragma once
// Reine Datenstrukturen (keine Arduino-Abhaengigkeit).

#include <cmath>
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

}  // namespace dash
