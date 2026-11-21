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
    "precipitation_probability_max":[85,20,0,70,90,null],
    "sunrise":["2026-11-20T07:40","2026-11-21T07:41","2026-11-22T07:43","2026-11-23T07:44",
      "2026-11-24T07:45","2026-11-25T07:47"],
    "sunset":["2026-11-20T16:50","2026-11-21T16:49","2026-11-22T16:49","2026-11-23T16:48",
      "2026-11-24T16:48","2026-11-25T16:47"],
    "uv_index_max":[1.2,1.7,0.45,1.1,null,0.9]}})";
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

// ---------------------------------------------------------------- Open-Meteo Air Quality
// Pollen stündlich für heute (gekürzt auf 6 Stunden); Birke mit null-Werten, Ambrosia nur null.
inline const char* pollen() {
  return R"({"latitude":46.9,"longitude":7.4000015,"generationtime_ms":0.27,
  "utc_offset_seconds":3600,"timezone":"Europe/Zurich","timezone_abbreviation":"GMT+1",
  "elevation":554.0,
  "hourly_units":{"time":"iso8601","alder_pollen":"grains/m³","birch_pollen":"grains/m³",
    "grass_pollen":"grains/m³","mugwort_pollen":"grains/m³","ragweed_pollen":"grains/m³"},
  "hourly":{
    "time":["2026-04-10T00:00","2026-04-10T04:00","2026-04-10T08:00","2026-04-10T12:00",
      "2026-04-10T16:00","2026-04-10T20:00"],
    "alder_pollen":[0.0,0.1,0.4,0.3,0.2,0.0],
    "birch_pollen":[2.5,null,48.0,95.5,61.2,null],
    "grass_pollen":[0.0,0.0,3.0,7.5,4.0,0.5],
    "mugwort_pollen":[0.0,0.0,0.0,0.0,0.0,0.0],
    "ragweed_pollen":[null,null,null,null,null,null]}})";
}

inline const char* pollenWinter() {
  return R"({"hourly":{"time":["2026-11-21T00:00"],"alder_pollen":[0.0],"birch_pollen":[0.0],
    "grass_pollen":[0.0],"mugwort_pollen":[0.0],"ragweed_pollen":[0.0]}})";
}

// ---------------------------------------------------------------- transport.opendata.ch
// Sa 21.11.2026: Abfahrten 20:36 (+2), 20:47 (+1), 20:51 (null), 21:02, ohne Zeit, 21:17, 21:21
inline const char* stationboard() {
  return R"({"stationboard":[
  {"stop":{"departureTimestamp":1795289760,"delay":2},"category":"B","number":"34","to":"Unterzollikofen, Bahnhof"},
  {"stop":{"departureTimestamp":1795290420,"delay":1},"category":"B","number":"34","to":"Zollikofen, Hirzenfeld"},
  {"stop":{"departureTimestamp":1795290660,"delay":null},"category":"B","number":"34","to":"Unterzollikofen, Bahnhof"},
  {"stop":{"departureTimestamp":1795291320,"delay":0},"category":"B","number":"34","to":"Zollikofen, Hirzenfeld"},
  {"stop":{"departureTimestamp":null,"delay":0},"category":"B","number":"34","to":"Ausfall"},
  {"stop":{"departureTimestamp":1795292220,"delay":0},"category":"B","number":"34","to":"Zollikofen, Hirzenfeld"},
  {"stop":{"departureTimestamp":1795292460,"delay":0},"category":"B","number":"34","to":"Unterzollikofen, Bahnhof"},
  {"stop":{"departureTimestamp":1795293120,"delay":0},"category":"B","number":"34","to":"Zollikofen, Hirzenfeld"}]})";
}

// Ohne fields[]: volle Antwort mit station und passList (Filter muss das verwerfen)
inline const char* stationboardFull() {
  return R"({"station":{"id":"8589048","name":"Zollikofen, Geisshubel","score":null,
  "coordinate":{"type":"WGS84","x":46.995,"y":7.457},"distance":null},
  "stationboard":[{"stop":{"station":{"id":"8589048","name":"Zollikofen, Geisshubel"},
    "arrival":null,"arrivalTimestamp":null,"departure":"2026-11-21T20:36:00+0100",
    "departureTimestamp":1795289760,"delay":2,"platform":null,
    "prognosis":{"platform":null,"arrival":null,"departure":"2026-11-21T20:38:00+0100"}},
    "name":"034001","category":"B","subcategory":null,"categoryCode":null,"number":"34",
    "operator":"BERNMOBIL","to":"Unterzollikofen, Bahnhof",
    "passList":[{"station":{"id":"8589048","name":"Zollikofen, Geisshubel"},"arrival":null,
      "departure":"2026-11-21T20:36:00+0100","delay":2},
      {"station":{"id":"8589049","name":"Zollikofen, Kreuz"},"arrival":"2026-11-21T20:38:00+0100",
      "departure":"2026-11-21T20:38:00+0100","delay":2}],
    "capacity1st":null,"capacity2nd":null}]})";
}

// Wie vom Geraet abgefragt (fields[] inkl. passList/station/name), Abend des 21.11.2026:
// 20:51 nach Unterzollikofen, 21:02 Hirzenfeld, 21:07 nach Bern ueber Unterzollikofen,
// 21:19 Hirzenfeld, 21:27 nach Bern ueber Unterzollikofen
inline const char* stationboardEvening() {
  return R"({"stationboard":[
  {"stop":{"departureTimestamp":1795290660,"delay":2},"category":"B","number":"34","to":"Unterzollikofen, Bahnhof",
   "passList":[{"station":{"name":null}},{"station":{"name":"Zollikofen, Erlachplatz"}},
     {"station":{"name":"Zollikofen, Lüftern"}},{"station":{"name":"Unterzollikofen, Bahnhof"}}]},
  {"stop":{"departureTimestamp":1795291320,"delay":1},"category":"B","number":"34","to":"Zollikofen, Hirzenfeld",
   "passList":[{"station":{"name":null}},{"station":{"name":"Zollikofen, Hirzenfeld"}}]},
  {"stop":{"departureTimestamp":1795291620,"delay":0},"category":"B","number":"34","to":"Bern, Bahnhof",
   "passList":[{"station":{"name":null}},{"station":{"name":"Zollikofen, Erlachplatz"}},
     {"station":{"name":"Unterzollikofen, Bahnhof"}},{"station":{"name":"Worblaufen, Bahnhofplatz"}},
     {"station":{"name":"Bern, Bahnhof"}}]},
  {"stop":{"departureTimestamp":1795292340,"delay":0},"category":"B","number":"34","to":"Zollikofen, Hirzenfeld",
   "passList":[{"station":{"name":null}},{"station":{"name":"Zollikofen, Hirzenfeld"}}]},
  {"stop":{"departureTimestamp":1795292820,"delay":null},"category":"B","number":"34","to":"Bern, Bahnhof",
   "passList":[{"station":{"name":null}},{"station":{"name":"Unterzollikofen, Bahnhof"}},
     {"station":{"name":"Bern, Bahnhof"}}]}]})";
}

inline const char* stationboardEmpty() { return R"({"stationboard":[]})"; }
inline const char* transportError() {
  return R"({"errors":[{"message":"Station not found"}]})";
}

}  // namespace fixtures
