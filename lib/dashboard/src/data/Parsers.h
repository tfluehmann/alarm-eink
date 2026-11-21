#pragma once
// JSON-Antworten der Web-APIs -> Datenstrukturen. Bei false bleibt out unveraendert.

#include <ArduinoJson.h>

#include <ctime>

#include "core/Models.h"

namespace dash {

// Open-Meteo /v1/forecast (current + daily). Erfordert mindestens daily.time[0];
// fehlende Einzelwerte werden zu NAN / -1.
bool parseOpenMeteo(JsonVariantConst doc, WeatherData& out);

// CoinGecko /simple/price?ids=bitcoin&vs_currencies=usd,chf&include_24hr_change=true
bool parseCoinGecko(JsonVariantConst doc, BitcoinData& out);

// Yahoo Finance /v8/finance/chart/<symbol>?range=5d&interval=1d
// Verwendet die juengsten Tagesbalken; ungueltige Kurse (null, <= 0) zaehlen nicht.
bool parseYahooChart(JsonVariantConst doc, time_t now, QuoteData& out);

// ArduinoJson-Filter mit genau den Feldern, die der jeweilige Parser liest. Spart Heap
// beim Parsen (z.B. Yahoo-"meta" mit tradingPeriods/validRanges, Open-Meteo-Units).
void buildOpenMeteoFilter(JsonDocument& filter);
void buildYahooChartFilter(JsonDocument& filter);

}  // namespace dash
