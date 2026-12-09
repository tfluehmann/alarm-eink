// JSON-Parser, Datenquellen (mit Fake-HTTP) und FetchCoordinator.

#include <unity.h>

#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "../support/Fakes.h"
#include "../support/Fixtures.h"
#include "data/FetchCoordinator.h"
#include "data/FetcherGroup.h"
#include "data/Scd41Sensor.h"
#include "data/Parsers.h"
#include "data/Providers.h"

using namespace dash;
using namespace fixtures;

void setUp() {}
void tearDown() {}

static JsonDocument parse(const std::string& json) {
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, json);
  TEST_ASSERT_FALSE_MESSAGE(err, err.c_str());
  return doc;
}

// ====================================================================== Open-Meteo

void test_openmeteo_parses_current_and_six_days() {
  WeatherData w;
  TEST_ASSERT_TRUE(parseOpenMeteo(parse(openMeteo()).as<JsonVariantConst>(), w));
  TEST_ASSERT_TRUE(w.valid);
  TEST_ASSERT_EQUAL_FLOAT(3.4f, w.currentTemp);
  TEST_ASSERT_EQUAL(3, w.currentCode);
  TEST_ASSERT_EQUAL_STRING("2026-11-20", w.days[0].date);
  TEST_ASSERT_EQUAL_STRING("2026-11-25", w.days[5].date);
  TEST_ASSERT_EQUAL(61, w.days[0].code);
  TEST_ASSERT_EQUAL_FLOAT(7.8f, w.days[0].tmax);
  TEST_ASSERT_EQUAL_FLOAT(-0.6f, w.days[1].tmin);
  TEST_ASSERT_EQUAL(85, w.days[0].rain);
  TEST_ASSERT_EQUAL(0, w.days[2].rain);
}

void test_openmeteo_null_rain_becomes_unknown() {
  WeatherData w;
  TEST_ASSERT_TRUE(parseOpenMeteo(parse(openMeteo()).as<JsonVariantConst>(), w));
  TEST_ASSERT_EQUAL(-1, w.days[5].rain);
}

void test_openmeteo_partial_response_uses_defaults() {
  WeatherData w;
  TEST_ASSERT_TRUE(parseOpenMeteo(parse(openMeteoPartial()).as<JsonVariantConst>(), w));
  TEST_ASSERT_TRUE(std::isnan(w.currentTemp));
  TEST_ASSERT_EQUAL(-1, w.currentCode);
  TEST_ASSERT_EQUAL_STRING("2026-11-22", w.days[1].date);
  TEST_ASSERT_EQUAL(-1, w.days[1].code);  // weather_code hat nur 1 Element
  TEST_ASSERT_TRUE(std::isnan(w.days[1].tmin));
  TEST_ASSERT_EQUAL(-1, w.days[0].rain);  // Feld fehlt ganz
  TEST_ASSERT_EQUAL_STRING("", w.days[2].date);
}

void test_openmeteo_without_dates_is_rejected_and_keeps_data() {
  WeatherData w;
  TEST_ASSERT_TRUE(parseOpenMeteo(parse(openMeteo()).as<JsonVariantConst>(), w));
  TEST_ASSERT_FALSE(parseOpenMeteo(
      parse(R"({"current":{"temperature_2m":9.9},"daily":{}})").as<JsonVariantConst>(), w));
  TEST_ASSERT_FALSE(parseOpenMeteo(
      parse(R"({"daily":{"time":[],"temperature_2m_max":[1]}})").as<JsonVariantConst>(), w));
  TEST_ASSERT_FALSE(
      parseOpenMeteo(parse(R"({"daily":{"time":[20261121]}})").as<JsonVariantConst>(), w));
  TEST_ASSERT_TRUE(w.valid);
  TEST_ASSERT_EQUAL_FLOAT(3.4f, w.currentTemp);
  TEST_ASSERT_EQUAL_STRING("2026-11-20", w.days[0].date);
  TEST_ASSERT_EQUAL_FLOAT(7.8f, w.days[0].tmax);
}

void test_openmeteo_filter_keeps_all_parsed_fields() {
  JsonDocument filter;
  buildOpenMeteoFilter(filter);
  JsonDocument doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, openMeteo(), DeserializationOption::Filter(filter)));
  TEST_ASSERT_TRUE(doc["daily_units"].isNull());  // Ballast verworfen
  WeatherData filtered, full;
  TEST_ASSERT_TRUE(parseOpenMeteo(doc.as<JsonVariantConst>(), filtered));
  TEST_ASSERT_TRUE(parseOpenMeteo(parse(openMeteo()).as<JsonVariantConst>(), full));
  TEST_ASSERT_EQUAL_FLOAT(full.currentTemp, filtered.currentTemp);
  TEST_ASSERT_EQUAL(full.currentCode, filtered.currentCode);
  for (int i = 0; i < kForecastDays; i++) {
    TEST_ASSERT_EQUAL_STRING(full.days[i].date, filtered.days[i].date);
    TEST_ASSERT_EQUAL(full.days[i].code, filtered.days[i].code);
    TEST_ASSERT_EQUAL_FLOAT(full.days[i].tmax, filtered.days[i].tmax);
    TEST_ASSERT_EQUAL_FLOAT(full.days[i].tmin, filtered.days[i].tmin);
    TEST_ASSERT_EQUAL(full.days[i].rain, filtered.days[i].rain);
  }
}

void test_openmeteo_error_body_keeps_previous_data() {
  WeatherData w;
  TEST_ASSERT_TRUE(parseOpenMeteo(parse(openMeteo()).as<JsonVariantConst>(), w));
  TEST_ASSERT_FALSE(parseOpenMeteo(parse(openMeteoError()).as<JsonVariantConst>(), w));
  TEST_ASSERT_TRUE(w.valid);
  TEST_ASSERT_EQUAL_FLOAT(3.4f, w.currentTemp);
  TEST_ASSERT_EQUAL_STRING("2026-11-20", w.days[0].date);
}

void test_openmeteo_daily_not_an_object() {
  WeatherData w;
  TEST_ASSERT_FALSE(parseOpenMeteo(parse(R"({"daily":[1,2,3]})").as<JsonVariantConst>(), w));
  TEST_ASSERT_FALSE(parseOpenMeteo(parse("null").as<JsonVariantConst>(), w));
  TEST_ASSERT_FALSE(w.valid);
}

void test_openmeteo_overlong_date_is_truncated_safely() {
  WeatherData w;
  TEST_ASSERT_TRUE(parseOpenMeteo(
      parse(R"({"daily":{"time":["2026-11-21T00:00:00Z"]}})").as<JsonVariantConst>(), w));
  TEST_ASSERT_EQUAL_STRING("2026-11-21", w.days[0].date);
}

// ====================================================================== CoinGecko

void test_coingecko_parses_prices_and_change() {
  BitcoinData b;
  TEST_ASSERT_TRUE(parseCoinGecko(parse(coinGecko()).as<JsonVariantConst>(), b));
  TEST_ASSERT_TRUE(b.valid);
  TEST_ASSERT_EQUAL_FLOAT(98765.43f, b.usd);
  TEST_ASSERT_EQUAL_FLOAT(87654.32f, b.chf);
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, -1.2345678f, b.change24h);
}

void test_coingecko_integer_price_and_missing_change() {
  BitcoinData b;
  TEST_ASSERT_TRUE(parseCoinGecko(parse(coinGeckoNoChange()).as<JsonVariantConst>(), b));
  TEST_ASSERT_EQUAL_FLOAT(45000.0f, b.usd);
  TEST_ASSERT_TRUE(std::isnan(b.change24h));
}

void test_coingecko_rate_limit_body_keeps_previous_data() {
  BitcoinData b;
  TEST_ASSERT_TRUE(parseCoinGecko(parse(coinGecko()).as<JsonVariantConst>(), b));
  TEST_ASSERT_FALSE(parseCoinGecko(parse(coinGeckoRateLimit()).as<JsonVariantConst>(), b));
  TEST_ASSERT_FALSE(parseCoinGecko(parse(coinGeckoNullUsd()).as<JsonVariantConst>(), b));
  TEST_ASSERT_TRUE(b.valid);
  TEST_ASSERT_EQUAL_FLOAT(98765.43f, b.usd);
}

void test_coingecko_empty_object() {
  BitcoinData b;
  TEST_ASSERT_FALSE(parseCoinGecko(parse("{}").as<JsonVariantConst>(), b));
  TEST_ASSERT_FALSE(b.valid);
}

// ====================================================================== Yahoo

void test_yahoo_sp500_during_trading_takes_thursday() {
  QuoteData q;
  const std::string json = sp500Week(kFri1430, kFri2100);
  TEST_ASSERT_TRUE(parseYahooChart(parse(json).as<JsonVariantConst>(), kFri1430 + 7200, q));
  TEST_ASSERT_TRUE(q.valid);
  TEST_ASSERT_EQUAL_FLOAT(6745.10f, q.close);
  TEST_ASSERT_EQUAL(kThu1430, (long)q.closeTime);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, 0.19578f, q.changePct);
}

void test_yahoo_sp500_after_close_takes_friday() {
  QuoteData q;
  const std::string json = sp500Week(kFri1430, kFri2100);
  TEST_ASSERT_TRUE(parseYahooChart(parse(json).as<JsonVariantConst>(), kFri2100 + 60, q));
  TEST_ASSERT_EQUAL_FLOAT(6760.55f, q.close);
  TEST_ASSERT_EQUAL(kFri1430, (long)q.closeTime);
}

void test_yahoo_sp500_weekend_and_monday_premarket_take_friday() {
  QuoteData q;
  TEST_ASSERT_TRUE(parseYahooChart(parse(sp500Week(kFri1430, kFri2100)).as<JsonVariantConst>(),
                                   1795283100 /* Sa */, q));
  TEST_ASSERT_EQUAL(kFri1430, (long)q.closeTime);
  TEST_ASSERT_TRUE(parseYahooChart(
      parse(sp500Week(kMon23_1430, kMon23_2100)).as<JsonVariantConst>(), kMon23_1430 - 3600, q));
  TEST_ASSERT_EQUAL(kFri1430, (long)q.closeTime);
}

void test_yahoo_gold_bar_starting_before_session_is_in_progress() {
  // Gold-Balken 05:00 UTC liegt innerhalb der Session 23:00 (Do) - 22:00 (Fr)
  QuoteData q;
  TEST_ASSERT_TRUE(parseYahooChart(parse(goldWeek(kThu2300, kFri2200)).as<JsonVariantConst>(),
                                   kFri0500 + 6 * 3600, q));
  TEST_ASSERT_EQUAL_FLOAT(2650.4f, q.close);
  TEST_ASSERT_EQUAL(kThu0500, (long)q.closeTime);
  // Nach Sessionende ist der Freitag abgeschlossen
  TEST_ASSERT_TRUE(parseYahooChart(parse(goldWeek(kThu2300, kFri2200)).as<JsonVariantConst>(),
                                   kFri2200 + 60, q));
  TEST_ASSERT_EQUAL(kFri0500, (long)q.closeTime);
}

void test_yahoo_null_closes_are_skipped() {
  // Feiertag am Donnerstag (close null) und laufender Freitag ohne Kurs
  QuoteData q;
  const std::string json =
      yahooChart("^GSPC", kFri1430, kFri2100,
                 "[1794839400,1794925800,1795012200,1795098600,1795185000]",
                 "[6702.15,6688.40,6731.92,null,null]");
  TEST_ASSERT_TRUE(parseYahooChart(parse(json).as<JsonVariantConst>(), kFri1430 + 60, q));
  TEST_ASSERT_EQUAL_FLOAT(6731.92f, q.close);
  TEST_ASSERT_EQUAL(kWed1430, (long)q.closeTime);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, (6731.92f / 6688.40f - 1.0f) * 100.0f, q.changePct);
}

void test_yahoo_null_close_in_previous_day_uses_day_before() {
  QuoteData q;
  const std::string json =
      yahooChart("^GSPC", kFri1430, kFri2100,
                 "[1794839400,1794925800,1795012200,1795098600,1795185000]",
                 "[6702.15,6688.40,null,6745.10,6760.55]");
  TEST_ASSERT_TRUE(parseYahooChart(parse(json).as<JsonVariantConst>(), kFri2100, q));
  TEST_ASSERT_EQUAL(kFri1430, (long)q.closeTime);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, (6760.55f / 6745.10f - 1.0f) * 100.0f, q.changePct);
}

void test_yahoo_too_few_closes_fails_and_keeps_data() {
  QuoteData q;
  TEST_ASSERT_TRUE(
      parseYahooChart(parse(sp500Week(kFri1430, kFri2100)).as<JsonVariantConst>(), kFri2100, q));
  const std::string json = yahooChart("^GSPC", kFri1430, kFri2100,
                                      "[1795098600,1795185000]", "[null,6760.55]");
  TEST_ASSERT_FALSE(parseYahooChart(parse(json).as<JsonVariantConst>(), kFri2100, q));
  TEST_ASSERT_TRUE(q.valid);
  TEST_ASSERT_EQUAL_FLOAT(6760.55f, q.close);
  TEST_ASSERT_EQUAL(kFri1430, (long)q.closeTime);
}

void test_yahoo_mismatched_array_lengths_use_shorter() {
  QuoteData q;
  const std::string json = yahooChart("^GSPC", 0, 0, "[1794839400,1794925800,1795012200]",
                                      "[6702.15,6688.40,6731.92,6745.10,6760.55]");
  TEST_ASSERT_TRUE(parseYahooChart(parse(json).as<JsonVariantConst>(), kFri2100, q));
  TEST_ASSERT_EQUAL(kWed1430, (long)q.closeTime);
}

void test_yahoo_uses_most_recent_bars_when_range_is_long() {
  // 20 Tagesbalken (mehr als intern gespeichert): die juengsten muessen zaehlen
  std::string ts = "[", cl = "[";
  for (int i = 0; i < 20; i++) {
    ts += std::to_string(kFri1430 - (19 - i) * 86400L) + (i < 19 ? "," : "]");
    cl += std::to_string(1000 + i) + (i < 19 ? "," : "]");
  }
  QuoteData q;
  TEST_ASSERT_TRUE(parseYahooChart(
      parse(yahooChart("^GSPC", kFri1430, kFri2100, ts, cl)).as<JsonVariantConst>(), kFri2100, q));
  TEST_ASSERT_EQUAL_FLOAT(1019.0f, q.close);
  TEST_ASSERT_EQUAL(kFri1430, (long)q.closeTime);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, (1019.0f / 1018.0f - 1.0f) * 100.0f, q.changePct);
}

void test_yahoo_non_numeric_and_zero_closes_are_skipped() {
  QuoteData q;
  const std::string json =
      yahooChart("^GSPC", kFri1430, kFri2100,
                 "[1794839400,1794925800,1795012200,1795098600,1795185000]",
                 R"([6702.15,6688.40,"n/a",0,6760.55])");
  TEST_ASSERT_TRUE(parseYahooChart(parse(json).as<JsonVariantConst>(), kFri2100, q));
  TEST_ASSERT_EQUAL(kFri1430, (long)q.closeTime);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, (6760.55f / 6688.40f - 1.0f) * 100.0f, q.changePct);
  TEST_ASSERT_TRUE(std::isfinite(q.changePct));
}

void test_yahoo_filter_keeps_all_parsed_fields() {
  JsonDocument filter;
  buildYahooChartFilter(filter);
  JsonDocument doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, sp500Week(kFri1430, kFri2100),
                                    DeserializationOption::Filter(filter)));
  TEST_ASSERT_TRUE(doc["chart"]["result"][0]["meta"]["validRanges"].isNull());
  TEST_ASSERT_TRUE(doc["chart"]["result"][0]["indicators"]["quote"][0]["open"].isNull());
  QuoteData q;
  TEST_ASSERT_TRUE(parseYahooChart(doc.as<JsonVariantConst>(), kFri1430 + 7200, q));
  TEST_ASSERT_EQUAL_FLOAT(6745.10f, q.close);  // Handelszeit erkannt -> Donnerstag
  TEST_ASSERT_EQUAL(kThu1430, (long)q.closeTime);
}

void test_yahoo_not_found_and_garbage() {
  QuoteData q;
  TEST_ASSERT_FALSE(parseYahooChart(parse(yahooNotFound()).as<JsonVariantConst>(), 0, q));
  TEST_ASSERT_FALSE(parseYahooChart(parse(R"({"chart":{"result":[]}})").as<JsonVariantConst>(), 0, q));
  TEST_ASSERT_FALSE(parseYahooChart(
      parse(R"({"chart":{"result":[{"meta":{}}]}})").as<JsonVariantConst>(), 0, q));
  TEST_ASSERT_FALSE(q.valid);
}

// ====================================================================== Datenquellen

void test_weather_provider_url_and_fetch() {
  fake::HttpClient http;
  fake::Logger log;
  WeatherProvider p(http, log, 46.9480, 7.4474, 30);
  http.respond("api.open-meteo.com", 200, openMeteo());
  TEST_ASSERT_TRUE(p.fetch(0));
  TEST_ASSERT_EQUAL(1, (int)http.requests.size());
  TEST_ASSERT_EQUAL_STRING(
      "https://api.open-meteo.com/v1/forecast?latitude=46.9480&longitude=7.4474"
      "&current=temperature_2m,weather_code"
      "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
      ",sunrise,sunset,uv_index_max"
      "&timezone=auto&forecast_days=6",
      http.requests[0].c_str());
  TEST_ASSERT_TRUE(p.data().valid);
  TEST_ASSERT_TRUE(http.usedFilter.at(0));
  TEST_ASSERT_EQUAL(30, p.intervalMinutes());
  TEST_ASSERT_EQUAL_STRING("Wetter: 3.4 C, Code 3\n", log.lines.at(0).c_str());
}

void test_weather_provider_http_error_keeps_data() {
  fake::HttpClient http;
  dash::NullLogger log;
  WeatherProvider p(http, log, 46.9480, 7.4474, 30);
  http.respond("open-meteo", 200, openMeteo());
  TEST_ASSERT_TRUE(p.fetch(0));
  http.respond("open-meteo", 503, "Service Unavailable");
  TEST_ASSERT_FALSE(p.fetch(0));
  http.respond("open-meteo", 400, openMeteoError());
  TEST_ASSERT_FALSE(p.fetch(0));
  http.respond("open-meteo", 200, R"({"daily":{"time":["2026-)");  // abgeschnitten
  TEST_ASSERT_FALSE(p.fetch(0));
  http.respond("open-meteo", 200, "<html>Bad Gateway</html>");
  TEST_ASSERT_FALSE(p.fetch(0));
  TEST_ASSERT_TRUE(p.data().valid);
  TEST_ASSERT_EQUAL_FLOAT(3.4f, p.data().currentTemp);
}

void test_bitcoin_provider() {
  fake::HttpClient http;
  fake::Logger log;
  BitcoinProvider p(http, log, 10);
  TEST_ASSERT_FALSE(p.fetch(0));  // keine Verbindung
  TEST_ASSERT_FALSE(p.data().valid);
  http.respond("api.coingecko.com", 200, coinGecko());
  TEST_ASSERT_TRUE(p.fetch(0));
  TEST_ASSERT_EQUAL_STRING(
      "https://api.coingecko.com/api/v3/simple/price?ids=bitcoin&vs_currencies=usd,chf"
      "&include_24hr_change=true",
      http.requests.back().c_str());
  TEST_ASSERT_EQUAL_STRING("Bitcoin: 98765 USD\n", log.lines.at(0).c_str());
  http.respond("api.coingecko.com", 429, coinGeckoRateLimit());
  TEST_ASSERT_FALSE(p.fetch(0));
  TEST_ASSERT_EQUAL_FLOAT(98765.43f, p.data().usd);
}

void test_yahoo_provider_uses_symbol_and_now() {
  fake::HttpClient http;
  fake::Logger log;
  YahooQuoteProvider spx(http, log, "%5EGSPC", "S&P 500", 30);
  YahooQuoteProvider gold(http, log, "GC%3DF", "Gold", 30);
  http.respond("chart/%5EGSPC?", 200, sp500Week(kFri1430, kFri2100));
  http.respond("chart/GC%3DF?", 200, goldWeek(kThu2300, kFri2200));

  TEST_ASSERT_TRUE(spx.fetch(kFri1430 + 60));
  TEST_ASSERT_EQUAL_STRING(
      "https://query1.finance.yahoo.com/v8/finance/chart/%5EGSPC?range=5d&interval=1d",
      http.requests.back().c_str());
  TEST_ASSERT_EQUAL(kThu1430, (long)spx.data().closeTime);
  TEST_ASSERT_EQUAL_STRING("S&P 500: 6745.10 (+0.20%)\n", log.lines.back().c_str());

  TEST_ASSERT_TRUE(gold.fetch(kFri2200));
  TEST_ASSERT_EQUAL_STRING("Gold", gold.name());
  TEST_ASSERT_TRUE(http.usedFilter.back());
  TEST_ASSERT_EQUAL_FLOAT(2661.9f, gold.data().close);
  // Quellen sind unabhaengig voneinander
  TEST_ASSERT_EQUAL_FLOAT(6745.10f, spx.data().close);
}

void test_yahoo_provider_refuses_without_valid_time() {
  fake::HttpClient http;
  fake::Logger log;
  YahooQuoteProvider spx(http, log, "%5EGSPC", "S&P 500", 30);
  http.respond("chart/%5EGSPC?", 200, sp500Week(kFri1430, kFri2100));
  TEST_ASSERT_FALSE(spx.fetch(42));  // Uhr seit Boot, noch kein NTP
  TEST_ASSERT_EQUAL(0, (int)http.requests.size());
  TEST_ASSERT_FALSE(spx.data().valid);
  TEST_ASSERT_EQUAL_STRING("S&P 500: Uhrzeit noch nicht gestellt\n", log.lines.at(0).c_str());
}

// ====================================================================== FetchCoordinator

static const time_t T0 = 1795283100;

// Ruft update() so oft auf, dass alle gleichzeitig faelligen Quellen drankommen.
static void updateAll(FetchCoordinator& fc) {
  for (int i = 0; i < FetchCoordinator::kMaxSources; i++) fc.update();
}

void test_coordinator_does_nothing_without_network() {
  fake::Network net;
  net.connected = false;
  fake::Clock clock(T0);
  dash::NullLogger log;
  FetchCoordinator fc(net, clock, log);
  fake::Provider p("A", 10);
  fc.add(p);
  fc.update(true);
  TEST_ASSERT_EQUAL(0, p.calls);
  TEST_ASSERT_EQUAL(1, net.ensureCalls);
  TEST_ASSERT_EQUAL(0, fc.state(0).lastTry);  // nichts versucht
}

void test_coordinator_connects_only_when_something_is_due() {
  fake::Network net;
  fake::Clock clock(T0);
  dash::NullLogger log;
  FetchCoordinator fc(net, clock, log);
  fake::Provider p("Bitcoin", 10);
  fc.add(p);
  fc.update();
  TEST_ASSERT_EQUAL(1, net.ensureCalls);
  for (int i = 0; i < 20; i++) {  // restliche Sekunden des Abruf-Fensters
    clock.advance(1);
    fc.update();
  }
  TEST_ASSERT_EQUAL(1, net.ensureCalls);  // kein (evtl. 20 s blockierender) Verbindungsaufbau
  TEST_ASSERT_EQUAL(1, p.calls);
  FetchCoordinator empty(net, clock, log);
  empty.update(true);
  TEST_ASSERT_EQUAL(1, net.ensureCalls);
}

void test_coordinator_fetches_one_source_per_update_in_registration_order() {
  fake::Network net;
  fake::Clock clock(T0);
  dash::NullLogger log;
  FetchCoordinator fc(net, clock, log);
  std::vector<std::string> calls;
  fake::Provider a("Wetter", 30, &calls), b("Bitcoin", 10, &calls), c("S&P", 30, &calls);
  fc.add(a);
  fc.add(b);
  fc.add(c);
  fc.update();
  TEST_ASSERT_EQUAL(1, (int)calls.size());
  TEST_ASSERT_EQUAL_STRING("Wetter", calls[0].c_str());
  clock.advance(1);  // naechster loop()-Durchlauf
  fc.update();
  clock.advance(1);
  fc.update();
  clock.advance(1);
  fc.update();  // nichts mehr faellig
  TEST_ASSERT_EQUAL(3, (int)calls.size());
  TEST_ASSERT_EQUAL_STRING("Bitcoin", calls[1].c_str());
  TEST_ASSERT_EQUAL_STRING("S&P", calls[2].c_str());
  TEST_ASSERT_EQUAL(T0, a.lastNow);
  TEST_ASSERT_EQUAL(T0, fc.state(0).lastOk);
  TEST_ASSERT_EQUAL(T0 + 2, fc.state(2).lastOk);
  TEST_ASSERT_EQUAL(T0 + 2, fc.newestSuccess());
}

void test_coordinator_force_fetches_all_in_one_call() {
  fake::Network net;
  fake::Clock clock(T0);
  dash::NullLogger log;
  FetchCoordinator fc(net, clock, log);
  std::vector<std::string> calls;
  fake::Provider a("Wetter", 30, &calls), b("Bitcoin", 10, &calls);
  fc.add(a);
  fc.add(b);
  fc.update(true);
  TEST_ASSERT_EQUAL(2, (int)calls.size());
  TEST_ASSERT_EQUAL_STRING("Wetter", calls[0].c_str());
  TEST_ASSERT_EQUAL_STRING("Bitcoin", calls[1].c_str());
  TEST_ASSERT_EQUAL(1, net.ensureCalls);
}

void test_coordinator_respects_intervals() {
  fake::Network net;
  fake::Clock clock(T0);
  dash::NullLogger log;
  FetchCoordinator fc(net, clock, log);
  fake::Provider btc("Bitcoin", 10), weather("Wetter", 30);
  fc.add(weather);
  fc.add(btc);
  updateAll(fc);
  TEST_ASSERT_EQUAL(1, weather.calls);
  TEST_ASSERT_EQUAL(1, btc.calls);
  clock.advance(5 * 60);
  updateAll(fc);
  TEST_ASSERT_EQUAL(1, btc.calls);
  clock.advance(5 * 60);  // +10 Min.
  updateAll(fc);
  TEST_ASSERT_EQUAL(2, btc.calls);
  TEST_ASSERT_EQUAL(1, weather.calls);
  clock.advance(20 * 60);  // +30 Min.
  updateAll(fc);
  TEST_ASSERT_EQUAL(2, weather.calls);
  TEST_ASSERT_EQUAL(T0 + 30 * 60, fc.newestSuccess());
}

void test_coordinator_retries_failed_source_once_per_minute_and_logs() {
  fake::Network net;
  fake::Clock clock(T0);
  fake::Logger log;
  FetchCoordinator fc(net, clock, log);
  fake::Provider p("Bitcoin", 10);
  p.succeed = false;
  fc.add(p);
  fc.update();
  clock.advance(30);  // gleiches Abruf-Fenster, 30 s spaeter
  fc.update();
  TEST_ASSERT_EQUAL(1, p.calls);
  clock.advance(30);
  fc.update();
  TEST_ASSERT_EQUAL(2, p.calls);
  TEST_ASSERT_EQUAL(0, fc.state(0).lastOk);
  TEST_ASSERT_EQUAL(T0 + 60, fc.state(0).lastTry);
  TEST_ASSERT_EQUAL(0, fc.newestSuccess());
  TEST_ASSERT_EQUAL(2, (int)log.lines.size());
  TEST_ASSERT_EQUAL_STRING("Abruf Bitcoin fehlgeschlagen\n", log.lines[0].c_str());
}

void test_coordinator_force_ignores_retry_wait() {
  fake::Network net;
  fake::Clock clock(T0);
  dash::NullLogger log;
  FetchCoordinator fc(net, clock, log);
  fake::Provider p("Wetter", 30);
  p.succeed = false;
  fc.add(p);
  fc.update();
  fc.update(true);
  TEST_ASSERT_EQUAL(2, p.calls);
  // force erzwingt aber keinen Abruf, solange das Intervall nach Erfolg laeuft
  p.succeed = true;
  clock.advance(1);
  fc.update(true);
  TEST_ASSERT_EQUAL(3, p.calls);
  fc.update(true);
  TEST_ASSERT_EQUAL(3, p.calls);
}

void test_coordinator_without_valid_time_fetches_but_records_no_success() {
  fake::Network net;
  fake::Clock clock(12);  // Sekunden seit Boot, NTP noch nicht synchronisiert
  dash::NullLogger log;
  FetchCoordinator fc(net, clock, log);
  fake::Provider p("Wetter", 30);
  fc.add(p);
  fc.update(true);  // Start: trotzdem holen, damit etwas angezeigt wird
  TEST_ASSERT_EQUAL(1, p.calls);
  TEST_ASSERT_EQUAL(0, fc.state(0).lastOk);  // kein falscher Stempel "Daten 01:00"
  TEST_ASSERT_EQUAL(0, fc.newestSuccess());
  clock.advance(30);
  fc.update();
  TEST_ASSERT_EQUAL(1, p.calls);  // weiterhin max. 1 Versuch pro Minute
  clock.set(T0);  // NTP synchronisiert -> sofort neu holen und Erfolg vermerken
  fc.update();
  TEST_ASSERT_EQUAL(2, p.calls);
  TEST_ASSERT_EQUAL(T0, fc.newestSuccess());
  clock.advance(60);
  fc.update();
  TEST_ASSERT_EQUAL(2, p.calls);  // jetzt gilt wieder das Intervall
}

void test_coordinator_capacity() {
  fake::Network net;
  fake::Clock clock(T0);
  dash::NullLogger log;
  FetchCoordinator fc(net, clock, log);
  fake::Provider p("X", 1);
  for (int i = 0; i < FetchCoordinator::kMaxSources; i++) TEST_ASSERT_TRUE(fc.add(p));
  TEST_ASSERT_FALSE(fc.add(p));
  TEST_ASSERT_EQUAL(FetchCoordinator::kMaxSources, fc.size());
}

void test_coordinator_with_real_providers_and_fake_http() {
  fake::Network net;
  fake::Clock clock(kFri1430 + 3600);
  fake::HttpClient http;
  dash::NullLogger log;
  FetchCoordinator fc(net, clock, log);
  WeatherProvider weather(http, log, 46.948, 7.4474, 30);
  BitcoinProvider btc(http, log, 10);
  YahooQuoteProvider spx(http, log, "%5EGSPC", "S&P 500", 30);
  fc.add(weather);
  fc.add(btc);
  fc.add(spx);
  http.respond("open-meteo", 200, openMeteo());
  http.respond("coingecko", 500, "");
  http.respond("%5EGSPC", 200, sp500Week(kFri1430, kFri2100));
  fc.update(true);
  TEST_ASSERT_TRUE(weather.data().valid);
  TEST_ASSERT_FALSE(btc.data().valid);
  TEST_ASSERT_TRUE(spx.data().valid);
  TEST_ASSERT_EQUAL(kThu1430, (long)spx.data().closeTime);  // Clock-Zeit wurde verwendet
  TEST_ASSERT_EQUAL(0, fc.state(1).lastOk);
  TEST_ASSERT_EQUAL(clock.now(), fc.state(2).lastOk);
}

// ====================================================================== Sonne / UV

void test_openmeteo_parses_sun_times_and_uv() {
  WeatherData w;
  TEST_ASSERT_TRUE(parseOpenMeteo(parse(openMeteo()).as<JsonVariantConst>(), w));
  TEST_ASSERT_EQUAL_STRING("07:41", w.days[1].sunrise);
  TEST_ASSERT_EQUAL_STRING("16:49", w.days[1].sunset);
  TEST_ASSERT_EQUAL_FLOAT(1.7f, w.days[1].uvMax);
  TEST_ASSERT_TRUE(std::isnan(w.days[4].uvMax));  // null
}

void test_openmeteo_without_sun_fields_leaves_them_empty() {
  WeatherData w;
  TEST_ASSERT_TRUE(parseOpenMeteo(parse(openMeteoPartial()).as<JsonVariantConst>(), w));
  TEST_ASSERT_EQUAL_STRING("", w.days[0].sunrise);
  TEST_ASSERT_EQUAL_STRING("", w.days[0].sunset);
  TEST_ASSERT_TRUE(std::isnan(w.days[0].uvMax));
  // Zeit ohne "T" wird nicht als Uhrzeit übernommen
  TEST_ASSERT_TRUE(parseOpenMeteo(
      parse(R"({"daily":{"time":["2026-11-21"],"sunrise":["07:41"],"sunset":[1]}})")
          .as<JsonVariantConst>(),
      w));
  TEST_ASSERT_EQUAL_STRING("", w.days[0].sunrise);
  TEST_ASSERT_EQUAL_STRING("", w.days[0].sunset);
}

void test_openmeteo_filter_keeps_sun_and_uv() {
  JsonDocument filter;
  buildOpenMeteoFilter(filter);
  JsonDocument doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, openMeteo(), DeserializationOption::Filter(filter)));
  WeatherData w;
  TEST_ASSERT_TRUE(parseOpenMeteo(doc.as<JsonVariantConst>(), w));
  TEST_ASSERT_EQUAL_STRING("07:43", w.days[2].sunrise);
  TEST_ASSERT_EQUAL_FLOAT(0.45f, w.days[2].uvMax);
}

// ====================================================================== Pollen

void test_pollen_daily_max_per_type_ignores_nulls() {
  PollenData p;
  TEST_ASSERT_TRUE(parsePollen(parse(pollen()).as<JsonVariantConst>(), p));
  TEST_ASSERT_TRUE(p.valid);
  TEST_ASSERT_EQUAL_FLOAT(0.4f, p.dailyMax[static_cast<int>(PollenType::Alder)]);
  TEST_ASSERT_EQUAL_FLOAT(95.5f, p.dailyMax[static_cast<int>(PollenType::Birch)]);
  TEST_ASSERT_EQUAL_FLOAT(7.5f, p.dailyMax[static_cast<int>(PollenType::Grass)]);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, p.dailyMax[static_cast<int>(PollenType::Mugwort)]);
  TEST_ASSERT_TRUE(std::isnan(p.dailyMax[static_cast<int>(PollenType::Ragweed)]));  // nur null
}

void test_pollen_missing_type_is_unknown_and_missing_hourly_rejected() {
  PollenData p;
  TEST_ASSERT_TRUE(parsePollen(parse(R"({"hourly":{"birch_pollen":[3.0]}})").as<JsonVariantConst>(), p));
  TEST_ASSERT_EQUAL_FLOAT(3.0f, p.dailyMax[static_cast<int>(PollenType::Birch)]);
  TEST_ASSERT_TRUE(std::isnan(p.dailyMax[static_cast<int>(PollenType::Grass)]));

  TEST_ASSERT_FALSE(parsePollen(parse(R"({"error":true,"reason":"x"})").as<JsonVariantConst>(), p));
  TEST_ASSERT_TRUE(p.valid);  // alte Daten bleiben
  TEST_ASSERT_EQUAL_FLOAT(3.0f, p.dailyMax[static_cast<int>(PollenType::Birch)]);
}

void test_pollen_filter_keeps_values_drops_units() {
  JsonDocument filter;
  buildPollenFilter(filter);
  JsonDocument doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, pollen(), DeserializationOption::Filter(filter)));
  TEST_ASSERT_TRUE(doc["hourly_units"].isNull());
  TEST_ASSERT_TRUE(doc["hourly"]["time"].isNull());
  PollenData p;
  TEST_ASSERT_TRUE(parsePollen(doc.as<JsonVariantConst>(), p));
  TEST_ASSERT_EQUAL_FLOAT(95.5f, p.dailyMax[static_cast<int>(PollenType::Birch)]);
}

void test_pollen_provider_url_and_fetch() {
  fake::HttpClient http;
  fake::Logger log;
  PollenProvider p(http, log, 46.9480, 7.4474, 60);
  http.respond("air-quality-api.open-meteo.com", 200, pollen());
  TEST_ASSERT_TRUE(p.fetch(0));
  TEST_ASSERT_EQUAL_STRING(
      "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=46.9480&longitude=7.4474"
      "&hourly=alder_pollen,birch_pollen,grass_pollen,mugwort_pollen,ragweed_pollen"
      "&timezone=auto&forecast_days=1",
      http.requests.at(0).c_str());
  TEST_ASSERT_TRUE(http.usedFilter.at(0));
  TEST_ASSERT_EQUAL(60, p.intervalMinutes());
  TEST_ASSERT_EQUAL_STRING("Pollen", p.name());
  TEST_ASSERT_EQUAL_STRING("Pollen: Birke stark\n", log.lines.at(0).c_str());

  http.respond("air-quality-api.open-meteo.com", 200, pollenWinter());
  TEST_ASSERT_TRUE(p.fetch(0));
  TEST_ASSERT_EQUAL_STRING("Pollen: keine\n", log.lines.at(1).c_str());
  http.respond("air-quality-api.open-meteo.com", 500, "");
  TEST_ASSERT_FALSE(p.fetch(0));
  TEST_ASSERT_TRUE(p.data().valid);
}

// ====================================================================== OeV

void test_stationboard_parses_departures_and_skips_missing_time() {
  TransitData t;
  TEST_ASSERT_TRUE(parseStationboard(parse(stationboard()).as<JsonVariantConst>(), t));
  TEST_ASSERT_TRUE(t.valid);
  TEST_ASSERT_EQUAL(7, t.count);  // 8 Einträge, einer ohne Zeit
  TEST_ASSERT_EQUAL_STRING("B", t.departures[0].category);
  TEST_ASSERT_EQUAL_STRING("34", t.departures[0].line);
  TEST_ASSERT_EQUAL_STRING("Unterzollikofen, Bahnhof", t.departures[0].destination);
  TEST_ASSERT_EQUAL(1795289760L, (long)t.departures[0].scheduled);
  TEST_ASSERT_EQUAL(2, t.departures[0].delayMin);
  TEST_ASSERT_EQUAL(0, t.departures[2].delayMin);  // delay null -> 0
  TEST_ASSERT_EQUAL(1795292220L, (long)t.departures[4].scheduled);  // "Ausfall" übersprungen
  TEST_ASSERT_EQUAL(1795292460L, (long)t.departures[5].scheduled);
  TEST_ASSERT_EQUAL(1795293120L, (long)t.departures[6].scheduled);
}

void test_stationboard_caps_at_max_departures() {
  std::string json = R"({"stationboard":[)";
  for (int i = 0; i < kMaxDepartures + 3; i++) {
    if (i) json += ",";
    json += R"({"stop":{"departureTimestamp":)" + std::to_string(1795289760 + i * 60) +
            R"(},"category":"B","number":"34","to":"X"})";
  }
  json += "]}";
  TransitData t;
  TEST_ASSERT_TRUE(parseStationboard(parse(json).as<JsonVariantConst>(), t));
  TEST_ASSERT_EQUAL(kMaxDepartures, t.count);
  TEST_ASSERT_EQUAL(1795289760L + (kMaxDepartures - 1) * 60L,
                    (long)t.departures[kMaxDepartures - 1].scheduled);
}

void test_stationboard_long_destination_is_cut_on_utf8_boundary() {
  std::string to(46, 'A');
  to += "\xC3\xBC";  // "ü" belegt Byte 46/47 -> passt nicht mehr in 47 Zeichen + NUL
  const std::string json = R"({"stationboard":[{"stop":{"departureTimestamp":1795289760},)"
                           R"("category":"B","number":"34","to":")" + to + R"("}]})";
  TransitData t;
  TEST_ASSERT_TRUE(parseStationboard(parse(json).as<JsonVariantConst>(), t));
  TEST_ASSERT_EQUAL_STRING(std::string(46, 'A').c_str(), t.departures[0].destination);
}

void test_stationboard_empty_is_valid_error_is_rejected() {
  TransitData t;
  TEST_ASSERT_TRUE(parseStationboard(parse(stationboard()).as<JsonVariantConst>(), t));
  TEST_ASSERT_FALSE(parseStationboard(parse(transportError()).as<JsonVariantConst>(), t));
  TEST_ASSERT_EQUAL(7, t.count);  // unverändert
  TEST_ASSERT_TRUE(parseStationboard(parse(stationboardEmpty()).as<JsonVariantConst>(), t));
  TEST_ASSERT_TRUE(t.valid);
  TEST_ASSERT_EQUAL(0, t.count);
}

void test_stationboard_long_strings_are_truncated_safely() {
  TransitData t;
  TEST_ASSERT_TRUE(parseStationboard(
      parse(R"({"stationboard":[{"stop":{"departureTimestamp":1},"category":"ABCDEFGH",
        "number":"1234567890","to":"Ein sehr sehr langer Zielname mit vielen Zeichen, Ortsteil Mitte"}]})")
          .as<JsonVariantConst>(),
      t));
  TEST_ASSERT_EQUAL(5, (int)strlen(t.departures[0].category));
  TEST_ASSERT_EQUAL(7, (int)strlen(t.departures[0].line));
  TEST_ASSERT_EQUAL(47, (int)strlen(t.departures[0].destination));
}

void test_stationboard_filter_drops_passlist() {
  JsonDocument filter;
  buildStationboardFilter(filter);
  JsonDocument doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, stationboardFull(), DeserializationOption::Filter(filter)));
  TEST_ASSERT_TRUE(doc["station"].isNull());
  TEST_ASSERT_TRUE(doc["stationboard"][0]["passList"].isNull());
  TEST_ASSERT_TRUE(doc["stationboard"][0]["operator"].isNull());
  TransitData t;
  TEST_ASSERT_TRUE(parseStationboard(doc.as<JsonVariantConst>(), t));
  TEST_ASSERT_EQUAL(1, t.count);
  TEST_ASSERT_EQUAL(2, t.departures[0].delayMin);
  TEST_ASSERT_EQUAL_STRING("Unterzollikofen, Bahnhof", t.departures[0].destination);
}

void test_stationboard_via_keeps_trips_passing_through() {
  TransitData t;
  TEST_ASSERT_TRUE(
      parseStationboard(parse(stationboardEvening()).as<JsonVariantConst>(), t, "Unterzollikofen"));
  TEST_ASSERT_EQUAL(3, t.count);  // Hirzenfeld-Fahrten fallen weg
  TEST_ASSERT_EQUAL_STRING("Unterzollikofen, Bahnhof", t.departures[0].destination);
  TEST_ASSERT_EQUAL_STRING("Bern, Bahnhof", t.departures[1].destination);  // über passList
  TEST_ASSERT_EQUAL(1795291620L, (long)t.departures[1].scheduled);
  TEST_ASSERT_EQUAL_STRING("Bern, Bahnhof", t.departures[2].destination);

  // ohne Filter (nullptr oder "") alle Fahrten
  TEST_ASSERT_TRUE(parseStationboard(parse(stationboardEvening()).as<JsonVariantConst>(), t));
  TEST_ASSERT_EQUAL(5, t.count);
  TEST_ASSERT_TRUE(parseStationboard(parse(stationboardEvening()).as<JsonVariantConst>(), t, ""));
  TEST_ASSERT_EQUAL(5, t.count);
}

void test_stationboard_via_matches_destination_without_passlist() {
  TransitData t;
  TEST_ASSERT_TRUE(
      parseStationboard(parse(stationboard()).as<JsonVariantConst>(), t, "Unterzollikofen"));
  TEST_ASSERT_EQUAL(3, t.count);  // nur Ziel "Unterzollikofen, Bahnhof"
  for (int i = 0; i < t.count; i++)
    TEST_ASSERT_EQUAL_STRING("Unterzollikofen, Bahnhof", t.departures[i].destination);
  // keine Fahrt in diese Richtung: gültig, aber leer
  TEST_ASSERT_TRUE(parseStationboard(parse(stationboard()).as<JsonVariantConst>(), t, "Thun"));
  TEST_ASSERT_TRUE(t.valid);
  TEST_ASSERT_EQUAL(0, t.count);
}

void test_stationboard_filter_with_passlist_keeps_only_station_names() {
  JsonDocument filter;
  buildStationboardFilter(filter, true);
  JsonDocument doc;
  TEST_ASSERT_FALSE(deserializeJson(doc, stationboardFull(), DeserializationOption::Filter(filter)));
  TEST_ASSERT_EQUAL_STRING("Zollikofen, Kreuz",
                           doc["stationboard"][0]["passList"][1]["station"]["name"] | "");
  TEST_ASSERT_TRUE(doc["stationboard"][0]["passList"][1]["departure"].isNull());
  TEST_ASSERT_TRUE(doc["stationboard"][0]["passList"][1]["station"]["id"].isNull());
  TransitData t;
  TEST_ASSERT_TRUE(parseStationboard(doc.as<JsonVariantConst>(), t, "Kreuz"));
  TEST_ASSERT_EQUAL(1, t.count);
}

void test_transit_provider_with_via_requests_passlist() {
  fake::HttpClient http;
  fake::Logger log;
  TransitProvider p(http, log, "8589048", 3, "Unterzollikofen");
  http.respond("transport.opendata.ch", 200, stationboardEvening());
  TEST_ASSERT_TRUE(p.fetch(0));
  TEST_ASSERT_EQUAL_STRING(
      "https://transport.opendata.ch/v1/stationboard?id=8589048&limit=16"
      "&fields%5B%5D=stationboard/category&fields%5B%5D=stationboard/number"
      "&fields%5B%5D=stationboard/to&fields%5B%5D=stationboard/stop/departureTimestamp"
      "&fields%5B%5D=stationboard/stop/delay&fields%5B%5D=stationboard/passList/station/name",
      http.requests.at(0).c_str());
  // der Filter muss die passList behalten, sonst fiele "Bern, Bahnhof" weg
  TEST_ASSERT_EQUAL(3, p.data().count);
  TEST_ASSERT_EQUAL_STRING("Bern, Bahnhof", p.data().departures[1].destination);
  TEST_ASSERT_EQUAL_STRING("OeV: 3 Abfahrten\n", log.lines.at(0).c_str());

  // leerer via-Text = alle Richtungen, ohne passList
  fake::HttpClient http2;
  TransitProvider all(http2, log, "8589048", 3, "");
  http2.respond("transport.opendata.ch", 200, stationboardEvening());
  TEST_ASSERT_TRUE(all.fetch(0));
  TEST_ASSERT_NULL(strstr(http2.requests.at(0).c_str(), "passList"));
  TEST_ASSERT_EQUAL(5, all.data().count);
}

void test_transit_provider_url_and_fetch() {
  fake::HttpClient http;
  fake::Logger log;
  TransitProvider p(http, log, "8589048", 3);
  http.respond("transport.opendata.ch", 200, stationboard());
  TEST_ASSERT_TRUE(p.fetch(0));
  TEST_ASSERT_EQUAL_STRING(
      "https://transport.opendata.ch/v1/stationboard?id=8589048&limit=10"
      "&fields%5B%5D=stationboard/category&fields%5B%5D=stationboard/number"
      "&fields%5B%5D=stationboard/to&fields%5B%5D=stationboard/stop/departureTimestamp"
      "&fields%5B%5D=stationboard/stop/delay",
      http.requests.at(0).c_str());
  TEST_ASSERT_TRUE(http.usedFilter.at(0));
  TEST_ASSERT_EQUAL(3, p.intervalMinutes());
  TEST_ASSERT_EQUAL_STRING("OeV: 7 Abfahrten\n", log.lines.at(0).c_str());
  http.respond("transport.opendata.ch", 429, "");
  TEST_ASSERT_FALSE(p.fetch(0));
  TEST_ASSERT_EQUAL(7, p.data().count);
}

// ====================================================================== SCD41-Sensor

static const std::vector<uint8_t> kReady = {0x80, 0x06, 0x04};
static const std::vector<uint8_t> kNotReady = {0x80, 0x00, 0xA2};
static const std::vector<uint8_t> kMeasurement = {0x01, 0xF4, 0x33, 0x66, 0x67,
                                                  0xA2, 0x5E, 0xB9, 0x3C};  // 500 ppm, 25 °C, 37 %

struct SensorFixture {
  fake::I2cBus bus;
  fake::Clock clock{1795283100};
  fake::Sleeper sleeper{clock};
  fake::Logger log;
  Scd41Sensor sensor{bus, sleeper, clock, log, 4.0f, 560};
};

void test_scd41_begin_stops_configures_and_starts() {
  SensorFixture f;
  TEST_ASSERT_TRUE(f.sensor.begin());
  TEST_ASSERT_TRUE(f.sensor.started());
  const std::vector<uint16_t> expected = {0x3F86, 0x241D, 0x2427, 0x21B1};
  TEST_ASSERT_TRUE(f.bus.commands() == expected);
  for (const auto& w : f.bus.writes) TEST_ASSERT_EQUAL_HEX8(0x62, w.address);
  // Argumente mit CRC: Offset 4 °C = 0x05DA (CRC 0x29), Hoehe 560 m = 0x0230 (CRC 0x9D)
  const std::vector<uint8_t> offset = {0x24, 0x1D, 0x05, 0xDA, 0x29};
  const std::vector<uint8_t> altitude = {0x24, 0x27, 0x02, 0x30, 0x9D};
  TEST_ASSERT_TRUE(f.bus.writes[1].data == offset);
  TEST_ASSERT_TRUE(f.bus.writes[2].data == altitude);
  TEST_ASSERT_TRUE(f.sleeper.totalMs >= 500);  // Wartezeit nach dem Stoppen
  TEST_ASSERT_EQUAL_STRING("SCD41: Messung gestartet (Offset 4.0 C, Hoehe 560 m)\n",
                           f.log.lines.back().c_str());
}

void test_scd41_begin_without_sensor_fails_and_logs() {
  SensorFixture f;
  f.bus.present = false;
  TEST_ASSERT_FALSE(f.sensor.begin());
  TEST_ASSERT_FALSE(f.sensor.started());
  TEST_ASSERT_EQUAL(1, (int)f.bus.writes.size());  // nur der Stopp-Befehl
  TEST_ASSERT_EQUAL_STRING("SCD41: keine Antwort an 0x62\n", f.log.lines.back().c_str());
}

void test_scd41_update_reads_measurement_when_ready() {
  SensorFixture f;
  TEST_ASSERT_TRUE(f.sensor.begin());
  f.bus.writes.clear();
  f.bus.queue(kReady);
  f.bus.queue(kMeasurement);
  f.sensor.update(false);
  const std::vector<uint16_t> expected = {0xE4B8, 0xEC05};
  TEST_ASSERT_TRUE(f.bus.commands() == expected);
  const IndoorData& d = f.sensor.data();
  TEST_ASSERT_TRUE(d.valid);
  TEST_ASSERT_EQUAL(500, d.co2);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 25.0f, d.temperature);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 37.0f, d.humidity);
  TEST_ASSERT_EQUAL((long)f.clock.now(), (long)d.measuredAt);
  TEST_ASSERT_EQUAL_STRING("Raum: 500 ppm, 25.0 C, 37 %\n", f.log.lines.back().c_str());
}

void test_scd41_update_without_new_data_keeps_old_values() {
  SensorFixture f;
  f.sensor.begin();
  f.bus.queue(kReady);
  f.bus.queue(kMeasurement);
  f.sensor.update(false);
  const time_t first = f.sensor.data().measuredAt;
  f.clock.advance(60);
  f.bus.writes.clear();
  f.bus.queue(kNotReady);
  f.sensor.update(false);
  TEST_ASSERT_EQUAL(1, (int)f.bus.writes.size());  // nur Status abgefragt
  TEST_ASSERT_EQUAL((long)first, (long)f.sensor.data().measuredAt);
  TEST_ASSERT_TRUE(f.sensor.data().valid);
}

void test_scd41_update_is_rate_limited_unless_forced() {
  SensorFixture f;
  f.sensor.begin();
  f.bus.writes.clear();
  f.bus.queue(kNotReady);
  f.sensor.update(false);
  TEST_ASSERT_EQUAL(1, (int)f.bus.writes.size());
  f.clock.advance(Scd41Sensor::kPollIntervalSec - 1);
  f.sensor.update(false);  // zu frueh
  TEST_ASSERT_EQUAL(1, (int)f.bus.writes.size());
  f.bus.queue(kNotReady);
  f.sensor.update(true);  // force
  TEST_ASSERT_EQUAL(2, (int)f.bus.writes.size());
  f.clock.advance(Scd41Sensor::kPollIntervalSec);
  f.bus.queue(kNotReady);
  f.sensor.update(false);
  TEST_ASSERT_EQUAL(3, (int)f.bus.writes.size());
}

void test_scd41_crc_error_keeps_previous_data() {
  SensorFixture f;
  f.sensor.begin();
  f.bus.queue(kReady);
  f.bus.queue(kMeasurement);
  f.sensor.update(false);
  f.clock.advance(60);
  std::vector<uint8_t> broken = kMeasurement;
  broken[0] = 0x07;  // CO2-Wort ohne passende CRC
  f.bus.queue(kReady);
  f.bus.queue(broken);
  f.sensor.update(false);
  TEST_ASSERT_EQUAL(500, f.sensor.data().co2);
  TEST_ASSERT_EQUAL_STRING("SCD41: Messung ungueltig\n", f.log.lines.back().c_str());
  TEST_ASSERT_TRUE(f.sensor.started());
}

void test_scd41_reinitialises_after_sensor_was_missing_or_unplugged() {
  SensorFixture f;
  f.bus.present = false;
  TEST_ASSERT_FALSE(f.sensor.begin());
  f.sensor.update(false);  // versucht erneut zu starten, Sensor fehlt weiter
  TEST_ASSERT_FALSE(f.sensor.started());
  f.bus.present = true;  // Sensor eingesteckt
  f.clock.advance(Scd41Sensor::kPollIntervalSec);
  f.bus.writes.clear();
  f.bus.queue(kReady);
  f.bus.queue(kMeasurement);
  f.sensor.update(false);
  TEST_ASSERT_TRUE(f.sensor.started());
  const std::vector<uint16_t> expected = {0x3F86, 0x241D, 0x2427, 0x21B1, 0xE4B8, 0xEC05};
  TEST_ASSERT_TRUE(f.bus.commands() == expected);
  TEST_ASSERT_TRUE(f.sensor.data().valid);
  // Status nicht lesbar (Stecker gezogen) -> beim naechsten Mal neu initialisieren
  f.clock.advance(Scd41Sensor::kPollIntervalSec);
  f.sensor.update(false);  // keine Antwort in der Warteschlange
  TEST_ASSERT_FALSE(f.sensor.started());
  TEST_ASSERT_TRUE(f.sensor.data().valid);  // alte Daten bleiben
}

void test_fetcher_group_updates_all_in_order() {
  std::vector<std::string> calls;
  struct Recorder : IFetcher {
    Recorder(std::vector<std::string>& c, const char* n) : calls(c), name(n) {}
    void update(bool force) override { calls.push_back(std::string(name) + (force ? "!" : "")); }
    std::vector<std::string>& calls;
    const char* name;
  };
  Recorder a(calls, "Sensor"), b(calls, "Web");
  FetcherGroup g;
  TEST_ASSERT_TRUE(g.add(a));
  TEST_ASSERT_TRUE(g.add(b));
  g.update(false);
  g.update(true);
  const std::vector<std::string> expected = {"Sensor", "Web", "Sensor!", "Web!"};
  TEST_ASSERT_TRUE(calls == expected);
  for (int i = 2; i < FetcherGroup::kMaxFetchers; i++) TEST_ASSERT_TRUE(g.add(a));
  TEST_ASSERT_FALSE(g.add(a));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_openmeteo_parses_current_and_six_days);
  RUN_TEST(test_openmeteo_null_rain_becomes_unknown);
  RUN_TEST(test_openmeteo_partial_response_uses_defaults);
  RUN_TEST(test_openmeteo_without_dates_is_rejected_and_keeps_data);
  RUN_TEST(test_openmeteo_filter_keeps_all_parsed_fields);
  RUN_TEST(test_openmeteo_error_body_keeps_previous_data);
  RUN_TEST(test_openmeteo_daily_not_an_object);
  RUN_TEST(test_openmeteo_overlong_date_is_truncated_safely);
  RUN_TEST(test_coingecko_parses_prices_and_change);
  RUN_TEST(test_coingecko_integer_price_and_missing_change);
  RUN_TEST(test_coingecko_rate_limit_body_keeps_previous_data);
  RUN_TEST(test_coingecko_empty_object);
  RUN_TEST(test_yahoo_sp500_during_trading_takes_thursday);
  RUN_TEST(test_yahoo_sp500_after_close_takes_friday);
  RUN_TEST(test_yahoo_sp500_weekend_and_monday_premarket_take_friday);
  RUN_TEST(test_yahoo_gold_bar_starting_before_session_is_in_progress);
  RUN_TEST(test_yahoo_null_closes_are_skipped);
  RUN_TEST(test_yahoo_null_close_in_previous_day_uses_day_before);
  RUN_TEST(test_yahoo_too_few_closes_fails_and_keeps_data);
  RUN_TEST(test_yahoo_mismatched_array_lengths_use_shorter);
  RUN_TEST(test_yahoo_uses_most_recent_bars_when_range_is_long);
  RUN_TEST(test_yahoo_non_numeric_and_zero_closes_are_skipped);
  RUN_TEST(test_yahoo_filter_keeps_all_parsed_fields);
  RUN_TEST(test_yahoo_not_found_and_garbage);
  RUN_TEST(test_weather_provider_url_and_fetch);
  RUN_TEST(test_weather_provider_http_error_keeps_data);
  RUN_TEST(test_bitcoin_provider);
  RUN_TEST(test_yahoo_provider_uses_symbol_and_now);
  RUN_TEST(test_yahoo_provider_refuses_without_valid_time);
  RUN_TEST(test_coordinator_does_nothing_without_network);
  RUN_TEST(test_coordinator_connects_only_when_something_is_due);
  RUN_TEST(test_coordinator_fetches_one_source_per_update_in_registration_order);
  RUN_TEST(test_coordinator_force_fetches_all_in_one_call);
  RUN_TEST(test_coordinator_respects_intervals);
  RUN_TEST(test_coordinator_retries_failed_source_once_per_minute_and_logs);
  RUN_TEST(test_coordinator_force_ignores_retry_wait);
  RUN_TEST(test_coordinator_without_valid_time_fetches_but_records_no_success);
  RUN_TEST(test_coordinator_capacity);
  RUN_TEST(test_coordinator_with_real_providers_and_fake_http);
  RUN_TEST(test_openmeteo_parses_sun_times_and_uv);
  RUN_TEST(test_openmeteo_without_sun_fields_leaves_them_empty);
  RUN_TEST(test_openmeteo_filter_keeps_sun_and_uv);
  RUN_TEST(test_pollen_daily_max_per_type_ignores_nulls);
  RUN_TEST(test_pollen_missing_type_is_unknown_and_missing_hourly_rejected);
  RUN_TEST(test_pollen_filter_keeps_values_drops_units);
  RUN_TEST(test_pollen_provider_url_and_fetch);
  RUN_TEST(test_stationboard_parses_departures_and_skips_missing_time);
  RUN_TEST(test_stationboard_caps_at_max_departures);
  RUN_TEST(test_stationboard_empty_is_valid_error_is_rejected);
  RUN_TEST(test_stationboard_long_strings_are_truncated_safely);
  RUN_TEST(test_stationboard_filter_drops_passlist);
  RUN_TEST(test_transit_provider_url_and_fetch);
  RUN_TEST(test_stationboard_via_keeps_trips_passing_through);
  RUN_TEST(test_stationboard_via_matches_destination_without_passlist);
  RUN_TEST(test_stationboard_filter_with_passlist_keeps_only_station_names);
  RUN_TEST(test_stationboard_long_destination_is_cut_on_utf8_boundary);
  RUN_TEST(test_transit_provider_with_via_requests_passlist);
  RUN_TEST(test_scd41_begin_stops_configures_and_starts);
  RUN_TEST(test_scd41_begin_without_sensor_fails_and_logs);
  RUN_TEST(test_scd41_update_reads_measurement_when_ready);
  RUN_TEST(test_scd41_update_without_new_data_keeps_old_values);
  RUN_TEST(test_scd41_update_is_rate_limited_unless_forced);
  RUN_TEST(test_scd41_crc_error_keeps_previous_data);
  RUN_TEST(test_scd41_reinitialises_after_sensor_was_missing_or_unplugged);
  RUN_TEST(test_fetcher_group_updates_all_in_order);
  return UNITY_END();
}
