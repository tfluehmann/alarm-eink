#pragma once
// Realistische API-Antworten (gekuerzt auf die relevanten Felder plus typische Extras).

#include <cstdio>
#include <string>

namespace fixtures {

// ---------------------------------------------------------------- Open-Meteo
// Abgerufen am Fr 20.11.2026 -> erster Tag ist "gestern", wenn heute der 21.11. ist.
inline const char* openMeteo() {
  return R"({"latitude":46.94,"longitude":7.44,"generationtime_ms":0.06,
  "utc_offset_seconds":3600,"timezone":"Europe/Zurich","timezone_abbreviation":"GMT+1",
  "elevation":549.0,
  "current_units":{"time":"iso8601","interval":"seconds","temperature_2m":"°C","weather_code":"wmo code"},
  "current":{"time":"2026-11-21T18:45","interval":900,"temperature_2m":3.4,"weather_code":3},
  "daily_units":{"time":"iso8601","weather_code":"wmo code","temperature_2m_max":"°C",
    "temperature_2m_min":"°C","precipitation_probability_max":"%"},
  "daily":{
    "time":["2026-11-20","2026-11-21","2026-11-22","2026-11-23","2026-11-24","2026-11-25"],
    "weather_code":[61,3,0,71,95,45],
    "temperature_2m_max":[7.8,6.4,8.2,1.5,4.0,2.6],
    "temperature_2m_min":[2.1,-0.6,-2.4,-3.5,0.4,-1.2],
    "precipitation_probability_max":[85,20,0,70,90,null]}})";
}

// Open-Meteo-Fehlerantwort (kommt mit HTTP 400, hier als Body getestet)
inline const char* openMeteoError() {
  return R"({"error":true,"reason":"Latitude must be in range of -90 to 90°. Given: 146.9."})";
}

// Nur "daily" ohne "current" und mit zu kurzen Arrays
inline const char* openMeteoPartial() {
  return R"({"daily":{"time":["2026-11-21","2026-11-22"],"weather_code":[2],
    "temperature_2m_max":[5.0,6.0],"temperature_2m_min":[1.0]}})";
}

// ---------------------------------------------------------------- CoinGecko
inline const char* coinGecko() {
  return R"({"bitcoin":{"usd":98765.43,"usd_24h_change":-1.2345678,"chf":87654.32}})";
}
inline const char* coinGeckoNoChange() { return R"({"bitcoin":{"usd":45000,"chf":40100.5}})"; }
inline const char* coinGeckoRateLimit() {
  return R"({"status":{"error_code":429,"error_message":"You've exceeded the Rate Limit."}})";
}
inline const char* coinGeckoNullUsd() { return R"({"bitcoin":{"usd":null,"chf":1}})"; }

// ---------------------------------------------------------------- Yahoo Finance
// Unix-Zeiten (UTC) der Handelswoche 16.-20.11.2026
constexpr long kMon1430 = 1794839400, kTue1430 = 1794925800, kWed1430 = 1795012200,
               kThu1430 = 1795098600, kFri1430 = 1795185000;
constexpr long kFri2100 = 1795208400;
constexpr long kMon23_1430 = 1795444200, kMon23_2100 = 1795467600;
// Gold-Balken beginnen um 05:00 UTC, Handelstag 23:00 (Vortag) - 22:00 UTC
constexpr long kMon0500 = 1794805200, kTue0500 = 1794891600, kWed0500 = 1794978000,
               kThu0500 = 1795064400, kFri0500 = 1795150800;
constexpr long kThu2300 = 1795129200, kFri2200 = 1795212000;

inline std::string yahooChart(const char* symbol, long regStart, long regEnd,
                              const std::string& timestamps, const std::string& closes) {
  char head[1024];
  snprintf(head, sizeof head,
           R"({"chart":{"result":[{"meta":{"currency":"USD","symbol":"%s","exchangeName":"SNP",
  "instrumentType":"INDEX","firstTradeDate":-1325583000,"regularMarketTime":%ld,"gmtoffset":-18000,
  "timezone":"EST","exchangeTimezoneName":"America/New_York","regularMarketPrice":6760.55,
  "chartPreviousClose":6690.0,"priceHint":2,
  "currentTradingPeriod":{"pre":{"timezone":"EST","start":%ld,"end":%ld,"gmtoffset":-18000},
    "regular":{"timezone":"EST","start":%ld,"end":%ld,"gmtoffset":-18000},
    "post":{"timezone":"EST","start":%ld,"end":%ld,"gmtoffset":-18000}},
  "dataGranularity":"1d","range":"5d","validRanges":["1d","5d","1mo","3mo","6mo","1y","5y","max"]},
  "timestamp":)",
           symbol, regEnd, regStart - 19800, regStart, regStart, regEnd, regEnd, regEnd + 14400);
  return std::string(head) + timestamps +
         R"(,"indicators":{"quote":[{"volume":[0,0,0,0,0],"open":[1,2,3,4,5],"close":)" + closes +
         R"(,"high":[1,2,3,4,5],"low":[1,2,3,4,5]}],"adjclose":[{"adjclose":)" + closes +
         R"(}]}}],"error":null}})";
}

inline std::string sp500Week(long regStart, long regEnd) {
  return yahooChart("^GSPC", regStart, regEnd,
                    "[1794839400,1794925800,1795012200,1795098600,1795185000]",
                    "[6702.15,6688.40,6731.92,6745.10,6760.55]");
}

inline std::string goldWeek(long regStart, long regEnd) {
  return yahooChart("GC=F", regStart, regEnd,
                    "[1794805200,1794891600,1794978000,1795064400,1795150800]",
                    "[2612.3,2630.8,2625.1,2650.4,2661.9]");
}

inline const char* yahooNotFound() {
  return R"({"chart":{"result":null,"error":{"code":"Not Found","description":"No data found, symbol may be delisted"}}})";
}

}  // namespace fixtures
