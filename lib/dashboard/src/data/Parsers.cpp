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
}

constexpr int kMaxBars = 16;
}  // namespace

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

}  // namespace dash
