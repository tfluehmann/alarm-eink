#include "data/Providers.h"

#include <cstdio>

#include "core/Exposure.h"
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
           ",sunrise,sunset,uv_index_max"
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

// ---------------------------------------------------------------- Pollen
PollenProvider::PollenProvider(IHttpClient& http, ILogger& log, double latitude, double longitude,
                               int intervalMin)
    : http_(http), log_(log), latitude_(latitude), longitude_(longitude),
      intervalMin_(intervalMin) {}

void PollenProvider::buildUrl(char* out, size_t len) const {
  int n = snprintf(out, len,
                   "https://air-quality-api.open-meteo.com/v1/air-quality"
                   "?latitude=%.4f&longitude=%.4f&hourly=",
                   latitude_, longitude_);
  for (int i = 0; i < kPollenTypes && n > 0 && static_cast<size_t>(n) < len; i++) {
    n += snprintf(out + n, len - n, "%s%s", i ? "," : "", pollenApiKey(static_cast<PollenType>(i)));
  }
  if (n > 0 && static_cast<size_t>(n) < len)
    snprintf(out + n, len - n, "&timezone=auto&forecast_days=1");
}

bool PollenProvider::fetch(time_t) {
  char url[300];
  buildUrl(url, sizeof url);
  JsonDocument filter;
  buildPollenFilter(filter);
  JsonDocument doc;
  if (!http_.getJson(url, doc, &filter)) return false;
  if (!parsePollen(doc.as<JsonVariantConst>(), data_)) return false;
  const PollenSummary top = strongestPollen(data_);
  if (top.level == PollenLevel::None) {
    log_.logf("Pollen: %s\n", pollenLevelText(top.level));
  } else {
    log_.logf("Pollen: %s %s\n", pollenName(top.type), pollenLevelText(top.level));
  }
  return true;
}

// ---------------------------------------------------------------- OeV
TransitProvider::TransitProvider(IHttpClient& http, ILogger& log, const char* stationId,
                                 int intervalMin, const char* via)
    : http_(http), log_(log), stationId_(stationId), intervalMin_(intervalMin),
      via_(via && *via ? via : nullptr) {}

namespace {
// Mit Richtungsfilter mehr Fahrten holen, weil ein Teil wegfaellt
constexpr int kStationboardLimitFiltered = 16;
}  // namespace

void TransitProvider::buildUrl(char* out, size_t len) const {
  // fields[] begrenzt die Antwort: ~0.5 kB fuer 10 Fahrten, mit Haltestellennamen
  // (Richtungsfilter) ~5 kB fuer 16 Fahrten; ohne fields[] waeren es >25 kB.
  snprintf(out, len,
           "https://transport.opendata.ch/v1/stationboard?id=%s&limit=%d"
           "&fields%%5B%%5D=stationboard/category&fields%%5B%%5D=stationboard/number"
           "&fields%%5B%%5D=stationboard/to&fields%%5B%%5D=stationboard/stop/departureTimestamp"
           "&fields%%5B%%5D=stationboard/stop/delay%s",
           stationId_, via_ ? kStationboardLimitFiltered : kMaxDepartures,
           via_ ? "&fields%5B%5D=stationboard/passList/station/name" : "");
}

bool TransitProvider::fetch(time_t) {
  char url[400];
  buildUrl(url, sizeof url);
  JsonDocument filter;
  buildStationboardFilter(filter, via_ != nullptr);
  JsonDocument doc;
  if (!http_.getJson(url, doc, &filter)) return false;
  if (!parseStationboard(doc.as<JsonVariantConst>(), data_, via_)) return false;
  log_.logf("OeV: %d Abfahrten\n", data_.count);
  return true;
}

}  // namespace dash
