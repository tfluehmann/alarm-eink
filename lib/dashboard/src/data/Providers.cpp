#include "data/Providers.h"

#include <cstdio>

#include "core/TimeValidity.h"
#include "data/Parsers.h"

namespace dash {

// ---------------------------------------------------------------- Wetter
WeatherProvider::WeatherProvider(IHttpClient& http, ILogger& log, double latitude,
                                 double longitude, int intervalMin)
    : http_(http), log_(log), latitude_(latitude), longitude_(longitude),
      intervalMin_(intervalMin) {}

void WeatherProvider::buildUrl(char* out, size_t len) const {
  snprintf(out, len,
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,weather_code"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
           "&timezone=auto&forecast_days=%d",
           latitude_, longitude_, kForecastDays);
}

bool WeatherProvider::fetch(time_t) {
  char url[400];
  buildUrl(url, sizeof url);
  JsonDocument filter;
  buildOpenMeteoFilter(filter);
  JsonDocument doc;
  if (!http_.getJson(url, doc, &filter)) return false;
  if (!parseOpenMeteo(doc.as<JsonVariantConst>(), data_)) return false;
  log_.logf("Wetter: %.1f C, Code %d\n", data_.currentTemp, data_.currentCode);
  return true;
}

// ---------------------------------------------------------------- Bitcoin
BitcoinProvider::BitcoinProvider(IHttpClient& http, ILogger& log, int intervalMin)
    : http_(http), log_(log), intervalMin_(intervalMin) {}

const char* BitcoinProvider::url() {
  return "https://api.coingecko.com/api/v3/simple/price"
         "?ids=bitcoin&vs_currencies=usd,chf&include_24hr_change=true";
}

bool BitcoinProvider::fetch(time_t) {
  JsonDocument doc;
  if (!http_.getJson(url(), doc, nullptr)) return false;
  if (!parseCoinGecko(doc.as<JsonVariantConst>(), data_)) return false;
  log_.logf("Bitcoin: %.0f USD\n", data_.usd);
  return true;
}

// ---------------------------------------------------------------- Yahoo
YahooQuoteProvider::YahooQuoteProvider(IHttpClient& http, ILogger& log, const char* symbol,
                                       const char* name, int intervalMin)
    : http_(http), log_(log), symbol_(symbol), name_(name), intervalMin_(intervalMin) {}

void YahooQuoteProvider::buildUrl(char* out, size_t len) const {
  snprintf(out, len,
           "https://query1.finance.yahoo.com/v8/finance/chart/%s?range=5d&interval=1d",
           symbol_);
}

bool YahooQuoteProvider::fetch(time_t now) {
  // Ohne gestellte Uhr laesst sich der laufende Handelstag nicht erkennen.
  if (!isPlausibleTime(now)) {
    log_.logf("%s: Uhrzeit noch nicht gestellt\n", name_);
    return false;
  }
  char url[160];
  buildUrl(url, sizeof url);
  JsonDocument filter;
  buildYahooChartFilter(filter);
  JsonDocument doc;
  if (!http_.getJson(url, doc, &filter)) return false;
  if (!parseYahooChart(doc.as<JsonVariantConst>(), now, data_)) return false;
  log_.logf("%s: %.2f (%+.2f%%)\n", name_, data_.close, data_.changePct);
  return true;
}

}  // namespace dash
