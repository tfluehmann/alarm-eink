#include "data/Parsers.h"

#include <cmath>
#include <cstring>

#include "core/YahooClose.h"

namespace dash {

namespace {
void copyString(char* dst, size_t len, const char* src) {
  if (len == 0) return;
  strncpy(dst, src ? src : "", len - 1);
  dst[len - 1] = '\0';
  // Ein beim Kuerzen halbiertes UTF-8-Zeichen am Ende entfernen.
  size_t n = strlen(dst);
  size_t start = n;
  while (start > 0 && (static_cast<unsigned char>(dst[start - 1]) & 0xC0) == 0x80) start--;
  if (start > 0) {
    const unsigned char lead = static_cast<unsigned char>(dst[start - 1]);
    const size_t need = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
    if (need > 1 && n - (start - 1) < need) dst[start - 1] = '\0';
  }
}

// "2026-11-21T07:41" -> "07:41"; sonst leer
void copyIsoTime(char* dst, size_t len, const char* iso) {
  const char* t = iso ? strchr(iso, 'T') : nullptr;
  copyString(dst, len, t ? t + 1 : "");
}

constexpr int kMaxBars = 16;

const char* const kPollenKeys[kPollenTypes] = {"alder_pollen", "birch_pollen", "grass_pollen",
                                               "mugwort_pollen", "ragweed_pollen"};
}  // namespace

const char* pollenApiKey(PollenType type) { return kPollenKeys[static_cast<int>(type)]; }

bool parseOpenMeteo(JsonVariantConst doc, WeatherData& out) {
  JsonObjectConst daily = doc["daily"];
  if (daily.isNull() || !daily["time"][0].is<const char*>()) return false;

  WeatherData w;
  w.currentTemp = doc["current"]["temperature_2m"] | NAN;
  w.currentCode = doc["current"]["weather_code"] | -1;
  for (int i = 0; i < kForecastDays; i++) {
    DayForecast& d = w.days[i];
    copyString(d.date, sizeof d.date, daily["time"][i] | "");
    d.code = daily["weather_code"][i] | -1;
    d.tmax = daily["temperature_2m_max"][i] | NAN;
    d.tmin = daily["temperature_2m_min"][i] | NAN;
    d.rain = daily["precipitation_probability_max"][i] | -1;
    copyIsoTime(d.sunrise, sizeof d.sunrise, daily["sunrise"][i] | "");
    copyIsoTime(d.sunset, sizeof d.sunset, daily["sunset"][i] | "");
    d.uvMax = daily["uv_index_max"][i] | NAN;
  }
  w.valid = true;
  out = w;
  return true;
}

bool parseCoinGecko(JsonVariantConst doc, BitcoinData& out) {
  const float usd = doc["bitcoin"]["usd"] | NAN;
  if (std::isnan(usd)) return false;
  out.usd = usd;
  out.chf = doc["bitcoin"]["chf"] | NAN;
  out.change24h = doc["bitcoin"]["usd_24h_change"] | NAN;
  out.valid = true;
  return true;
}

bool parseYahooChart(JsonVariantConst doc, time_t now, QuoteData& out) {
  JsonObjectConst r = doc["chart"]["result"][0];
  if (r.isNull()) return false;
  JsonArrayConst ts = r["timestamp"];
  JsonArrayConst cl = r["indicators"]["quote"][0]["close"];
  TradingPeriod regular;
  regular.start = r["meta"]["currentTradingPeriod"]["regular"]["start"] | 0L;
  regular.end = r["meta"]["currentTradingPeriod"]["regular"]["end"] | 0L;

  // Die juengsten kMaxBars Balken mit gueltigem Schlusskurs, von hinten aufgefuellt
  // (Balken ohne Kurs, z.B. null an Feiertagen, werden uebersprungen).
  const size_t n = ts.size() < cl.size() ? ts.size() : cl.size();
  DailyClose bars[kMaxBars];
  int first = kMaxBars;
  for (size_t i = n; i-- > 0 && first > 0;) {
    if (!cl[i].is<float>()) continue;
    const float close = cl[i].as<float>();
    if (!std::isfinite(close) || close <= 0.0f) continue;
    bars[--first] = DailyClose{ts[i].as<long>(), close};
  }

  const CloseSelection sel =
      selectLastCompletedClose(bars + first, kMaxBars - first, regular, now);
  if (!sel.ok) return false;
  out.close = sel.close;
  out.changePct = sel.changePct;
  out.closeTime = sel.closeTime;
  out.valid = true;
  return true;
}

bool parsePollen(JsonVariantConst doc, PollenData& out) {
  JsonObjectConst hourly = doc["hourly"];
  if (hourly.isNull()) return false;
  PollenData p;
  for (int i = 0; i < kPollenTypes; i++) {
    float maxValue = NAN;
    for (JsonVariantConst v : hourly[kPollenKeys[i]].as<JsonArrayConst>()) {
      if (!v.is<float>()) continue;  // null = kein Wert
      const float value = v.as<float>();
      if (std::isfinite(value) && (std::isnan(maxValue) || value > maxValue)) maxValue = value;
    }
    p.dailyMax[i] = maxValue;
  }
  p.valid = true;
  out = p;
  return true;
}

namespace {
bool contains(const char* text, const char* part) { return text && strstr(text, part); }

// Faehrt die Fahrt in Richtung via (Ziel oder eine Haltestelle unterwegs)?
bool passesVia(JsonVariantConst e, const char* via) {
  if (!via || !*via) return true;
  if (contains(e["to"] | "", via)) return true;
  for (JsonVariantConst stop : e["passList"].as<JsonArrayConst>())
    if (contains(stop["station"]["name"] | "", via)) return true;
  return false;
}
}  // namespace

bool parseStationboard(JsonVariantConst doc, TransitData& out, const char* via) {
  JsonArrayConst board = doc["stationboard"];
  if (board.isNull()) return false;
  TransitData t;
  for (JsonVariantConst e : board) {
    if (t.count >= kMaxDepartures) break;
    const long ts = e["stop"]["departureTimestamp"] | 0L;
    if (ts <= 0) continue;  // ohne Abfahrtszeit nicht anzeigbar
    if (!passesVia(e, via)) continue;
    Departure& d = t.departures[t.count++];
    d.scheduled = ts;
    d.delayMin = e["stop"]["delay"] | 0;
    copyString(d.category, sizeof d.category, e["category"] | "");
    copyString(d.line, sizeof d.line, e["number"] | "");
    copyString(d.destination, sizeof d.destination, e["to"] | "");
  }
  t.valid = true;
  out = t;
  return true;
}

void buildOpenMeteoFilter(JsonDocument& filter) {
  filter.clear();
  filter["current"]["temperature_2m"] = true;
  filter["current"]["weather_code"] = true;
  filter["daily"] = true;
}

void buildYahooChartFilter(JsonDocument& filter) {
  filter.clear();
  JsonObject r = filter["chart"]["result"].add<JsonObject>();  // gilt fuer alle Elemente
  r["timestamp"] = true;
  r["indicators"]["quote"].add<JsonObject>()["close"] = true;
  r["meta"]["currentTradingPeriod"]["regular"] = true;
}

void buildPollenFilter(JsonDocument& filter) {
  filter.clear();
  for (const char* key : kPollenKeys) filter["hourly"][key] = true;
}

void buildStationboardFilter(JsonDocument& filter, bool withPassList) {
  filter.clear();
  JsonObject e = filter["stationboard"].add<JsonObject>();  // gilt fuer alle Elemente
  e["category"] = true;
  e["number"] = true;
  e["to"] = true;
  e["stop"]["departureTimestamp"] = true;
  e["stop"]["delay"] = true;
  if (withPassList) e["passList"].add<JsonObject>()["station"]["name"] = true;
}

}  // namespace dash
