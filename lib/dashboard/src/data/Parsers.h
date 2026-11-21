#pragma once
// JSON-Antworten der Web-APIs -> Datenstrukturen. Bei false bleibt out unveraendert.

#include <ArduinoJson.h>

#include <ctime>

#include "core/Models.h"

namespace dash {

// Open-Meteo /v1/forecast (current + daily, inkl. sunrise/sunset/uv_index_max).
// Erfordert mindestens daily.time[0]; fehlende Einzelwerte werden zu NAN / -1 / "".
bool parseOpenMeteo(JsonVariantConst doc, WeatherData& out);

// CoinGecko /simple/price?ids=bitcoin&vs_currencies=usd,chf&include_24hr_change=true
bool parseCoinGecko(JsonVariantConst doc, BitcoinData& out);

// Yahoo Finance /v8/finance/chart/<symbol>?range=5d&interval=1d
// Verwendet die juengsten Tagesbalken; ungueltige Kurse (null, <= 0) zaehlen nicht.
bool parseYahooChart(JsonVariantConst doc, time_t now, QuoteData& out);

// Open-Meteo Air Quality /v1/air-quality?hourly=<pollen>&forecast_days=1
// Tagesmaximum je Pollenart; erfordert das Objekt "hourly".
bool parsePollen(JsonVariantConst doc, PollenData& out);

// transport.opendata.ch /v1/stationboard. Leere Liste ist gueltig (z.B. nachts).
// via (optional): nur Fahrten behalten, deren Ziel oder eine Haltestelle der passList
// diesen Text enthaelt (Richtungsfilter); nullptr/"" = alle.
bool parseStationboard(JsonVariantConst doc, TransitData& out, const char* via = nullptr);

// Query-Parameter-Namen der Pollenarten in PollenType-Reihenfolge ("alder_pollen", ...)
const char* pollenApiKey(PollenType type);

// ArduinoJson-Filter mit genau den Feldern, die der jeweilige Parser liest. Spart Heap
// beim Parsen (z.B. Yahoo-"meta" mit tradingPeriods/validRanges, Open-Meteo-Units).
void buildOpenMeteoFilter(JsonDocument& filter);
void buildYahooChartFilter(JsonDocument& filter);
void buildPollenFilter(JsonDocument& filter);
// withPassList: Haltestellennamen der Fahrt behalten (fuer den Richtungsfilter)
void buildStationboardFilter(JsonDocument& filter, bool withPassList = false);

}  // namespace dash
