// Reine Logik: Formatierung, Kalender, deutsche Texte, Wettercodes, Prognose-Tage,
// Zeitplanung, Auswahl des Yahoo-Schlusskurses, UV-/Pollen-Stufen und OeV-Abfahrten.

#include <unity.h>

#include <cmath>
#include <cstring>
#include <string>

#include "core/CivilDate.h"
#include "core/Exposure.h"
#include "core/Forecast.h"
#include "core/Format.h"
#include "core/GermanText.h"
#include "core/Scd41Protocol.h"
#include "core/Scheduling.h"
#include "core/Transit.h"
#include "core/WeatherCode.h"
#include "core/YahooClose.h"

using namespace dash;

void setUp() {}
void tearDown() {}

#define ASSERT_STR(expected, actual) TEST_ASSERT_EQUAL_STRING(expected, std::string(actual).c_str())

// ====================================================================== Format

void test_formatNumber_groups_thousands_with_apostrophe() {
  ASSERT_STR("0", formatNumber(0, 0));
  ASSERT_STR("999", formatNumber(999, 0));
  ASSERT_STR("1'000", formatNumber(1000, 0));
  ASSERT_STR("59'931.20", formatNumber(59931.2, 2));
  ASSERT_STR("1'234'567.89", formatNumber(1234567.891, 2));
  ASSERT_STR("100'000", formatNumber(100000, 0));
}

void test_formatNumber_negative_values() {
  ASSERT_STR("-1'234.5", formatNumber(-1234.5, 1));
  ASSERT_STR("-12", formatNumber(-12, 0));
  ASSERT_STR("-999'999", formatNumber(-999999, 0));
}

void test_formatNumber_rounding_can_add_a_group() {
  ASSERT_STR("2'000", formatNumber(1999.6, 0));
  ASSERT_STR("1'000.00", formatNumber(999.996, 2));
  ASSERT_STR("98'765", formatNumber(98765.43, 0));
}

void test_formatNumber_small_negative_rounds_to_minus_zero() {
  // Bestehendes Verhalten: Vorzeichen kommt vom ungerundeten Wert.
  ASSERT_STR("-0", formatNumber(-0.4, 0));
}

void test_formatNumber_nan() {
  // Fehlende Werte werden als "-" statt "nan" angezeigt
  ASSERT_STR("-", formatNumber(NAN, 2));
  ASSERT_STR("-", formatNumber(INFINITY, 0));
  ASSERT_STR("-", formatPercent(NAN));
}

void test_formatNumber_large_values_are_not_truncated() {
  ASSERT_STR("1'000'000'000'000'000'000.00", formatNumber(1e18, 2));
  // 2^100 ist exakt darstellbar (31 Stellen; frueher wurde ab ~29 Stellen abgeschnitten)
  ASSERT_STR("1'267'650'600'228'229'401'496'703'205'376", formatNumber(std::ldexp(1.0, 100), 0));
}

void test_formatPercent_sign_and_two_decimals() {
  ASSERT_STR("+1.23 %", formatPercent(1.234));
  ASSERT_STR("-2.35 %", formatPercent(-2.346));
  ASSERT_STR("+0.00 %", formatPercent(0.0));
  ASSERT_STR("+12.50 %", formatPercent(12.5));
}

// ====================================================================== Kalender

void test_parse_and_format_iso_date() {
  CivilDate d;
  TEST_ASSERT_TRUE(parseIsoDate("2026-11-21", d));
  TEST_ASSERT_EQUAL(2026, d.year);
  TEST_ASSERT_EQUAL(11, d.month);
  TEST_ASSERT_EQUAL(21, d.day);
  char buf[11];
  formatIsoDate(CivilDate{2027, 1, 2}, buf, sizeof buf);
  TEST_ASSERT_EQUAL_STRING("2027-01-02", buf);
  TEST_ASSERT_FALSE(parseIsoDate("", d));
  TEST_ASSERT_FALSE(parseIsoDate("morgen", d));
  TEST_ASSERT_FALSE(parseIsoDate(nullptr, d));
}

void test_weekday_of_known_dates() {
  TEST_ASSERT_EQUAL(4, weekdayOf(CivilDate{1970, 1, 1}));  // Do
  TEST_ASSERT_EQUAL(2, weekdayOf(CivilDate{2000, 2, 29}));  // Di
  TEST_ASSERT_EQUAL(6, weekdayOf(CivilDate{2026, 11, 21}));  // Sa
  TEST_ASSERT_EQUAL(1, weekdayOf(CivilDate{2026, 11, 23}));  // Mo
  TEST_ASSERT_EQUAL(5, weekdayOf(CivilDate{2027, 1, 1}));  // Fr
}

void test_addDays_across_month_year_and_leap_day() {
  TEST_ASSERT_TRUE(addDays(CivilDate{2026, 11, 30}, 1) == (CivilDate{2026, 12, 1}));
  TEST_ASSERT_TRUE(addDays(CivilDate{2026, 12, 31}, 1) == (CivilDate{2027, 1, 1}));
  TEST_ASSERT_TRUE(addDays(CivilDate{2028, 2, 28}, 1) == (CivilDate{2028, 2, 29}));
  TEST_ASSERT_TRUE(addDays(CivilDate{2027, 2, 28}, 1) == (CivilDate{2027, 3, 1}));
  TEST_ASSERT_TRUE(addDays(CivilDate{2027, 1, 1}, -1) == (CivilDate{2026, 12, 31}));
}

// ====================================================================== Deutsche Texte

void test_compactDate_german() {
  struct tm t = {};
  t.tm_year = 126;
  t.tm_mon = 10;
  t.tm_mday = 21;
  t.tm_wday = 6;
  ASSERT_STR("Sa. 21. Nov 26", compactDate(t));
  t.tm_mon = 2;
  t.tm_mday = 3;
  t.tm_wday = 2;
  ASSERT_STR("Di. 3. Mär 26", compactDate(t));  // Tag ohne führende Null
  t.tm_year = 105;                             // 2005 -> "05"
  t.tm_mon = 0;
  ASSERT_STR("Di. 3. Jan 05", compactDate(t));
}

void test_month_short_names() {
  const char* expected[] = {"Jan", "Feb", "Mär", "Apr", "Mai", "Jun",
                            "Jul", "Aug", "Sep", "Okt", "Nov", "Dez"};
  for (int m = 0; m < 12; m++) TEST_ASSERT_EQUAL_STRING(expected[m], monthShort(m));
  TEST_ASSERT_EQUAL_STRING("?", monthShort(12));
  TEST_ASSERT_EQUAL_STRING("?", monthShort(-1));
}

void test_short_names_and_out_of_range() {
  TEST_ASSERT_EQUAL_STRING("So", weekdayShort(0));
  TEST_ASSERT_EQUAL_STRING("Sa", weekdayShort(6));
  TEST_ASSERT_EQUAL_STRING("Donnerstag", weekdayLong(4));
  TEST_ASSERT_EQUAL_STRING("Dezember", monthName(11));
  TEST_ASSERT_EQUAL_STRING("?", weekdayShort(7));
  TEST_ASSERT_EQUAL_STRING("?", monthName(-1));
  ASSERT_STR("Fr 20.11.", shortDayDate(5, 20, 11));
  ASSERT_STR("Mo 2.1.", shortDayDate(1, 2, 1));
}

// ====================================================================== Wettercodes

void test_weather_text_for_all_groups() {
  TEST_ASSERT_EQUAL_STRING("Klar", weatherText(0));
  TEST_ASSERT_EQUAL_STRING("Leicht bewölkt", weatherText(1));
  TEST_ASSERT_EQUAL_STRING("Leicht bewölkt", weatherText(2));
  TEST_ASSERT_EQUAL_STRING("Bedeckt", weatherText(3));
  TEST_ASSERT_EQUAL_STRING("Nebel", weatherText(45));
  TEST_ASSERT_EQUAL_STRING("Nebel", weatherText(48));
  TEST_ASSERT_EQUAL_STRING("Nieselregen", weatherText(51));
  TEST_ASSERT_EQUAL_STRING("Nieselregen", weatherText(57));
  TEST_ASSERT_EQUAL_STRING("Regen", weatherText(61));
  TEST_ASSERT_EQUAL_STRING("Regen", weatherText(67));
  TEST_ASSERT_EQUAL_STRING("Schnee", weatherText(71));
  TEST_ASSERT_EQUAL_STRING("Schnee", weatherText(77));
  TEST_ASSERT_EQUAL_STRING("Regenschauer", weatherText(80));
  TEST_ASSERT_EQUAL_STRING("Regenschauer", weatherText(82));
  TEST_ASSERT_EQUAL_STRING("Schneeschauer", weatherText(85));
  TEST_ASSERT_EQUAL_STRING("Schneeschauer", weatherText(86));
  TEST_ASSERT_EQUAL_STRING("Gewitter", weatherText(95));
  TEST_ASSERT_EQUAL_STRING("Gewitter", weatherText(99));
  TEST_ASSERT_EQUAL_STRING("-", weatherText(-1));
  TEST_ASSERT_EQUAL_STRING("-", weatherText(4));
}

void test_weather_icon_mapping() {
  TEST_ASSERT_TRUE(weatherIcon(0) == WeatherIcon::Clear);
  TEST_ASSERT_TRUE(weatherIcon(2) == WeatherIcon::PartlyCloudy);
  TEST_ASSERT_TRUE(weatherIcon(3) == WeatherIcon::Overcast);
  TEST_ASSERT_TRUE(weatherIcon(48) == WeatherIcon::Fog);
  TEST_ASSERT_TRUE(weatherIcon(51) == WeatherIcon::LightRain);
  TEST_ASSERT_TRUE(weatherIcon(61) == WeatherIcon::LightRain);
  TEST_ASSERT_TRUE(weatherIcon(80) == WeatherIcon::LightRain);
  TEST_ASSERT_TRUE(weatherIcon(63) == WeatherIcon::HeavyRain);
  TEST_ASSERT_TRUE(weatherIcon(82) == WeatherIcon::HeavyRain);
  TEST_ASSERT_TRUE(weatherIcon(73) == WeatherIcon::Snow);
  TEST_ASSERT_TRUE(weatherIcon(86) == WeatherIcon::Snow);
  TEST_ASSERT_TRUE(weatherIcon(96) == WeatherIcon::Thunder);
  // unbekannte Codes -> Regen-Icon (bisheriges Verhalten)
  TEST_ASSERT_TRUE(weatherIcon(-1) == WeatherIcon::HeavyRain);
  TEST_ASSERT_EQUAL(3, rainDropCount(WeatherIcon::LightRain));
  TEST_ASSERT_EQUAL(4, rainDropCount(WeatherIcon::HeavyRain));
}

// ====================================================================== Prognose-Tage

static void setDays(DayForecast* days, const char* const* dates) {
  for (int i = 0; i < kForecastDays; i++) {
    strncpy(days[i].date, dates[i], sizeof days[i].date - 1);
    days[i].date[sizeof days[i].date - 1] = 0;
  }
}

void test_forecast_starts_today_when_fetched_today() {
  DayForecast days[kForecastDays];
  const char* dates[] = {"2026-11-21", "2026-11-22", "2026-11-23",
                         "2026-11-24", "2026-11-25", "2026-11-26"};
  setDays(days, dates);
  TEST_ASSERT_EQUAL(0, findForecastStart(days, kForecastDays, CivilDate{2026, 11, 21}));
}

void test_forecast_skips_yesterday_after_midnight() {
  // Daten vom 20.11. abends, nach Mitternacht noch nicht neu geholt
  DayForecast days[kForecastDays];
  const char* dates[] = {"2026-11-20", "2026-11-21", "2026-11-22",
                         "2026-11-23", "2026-11-24", "2026-11-25"};
  setDays(days, dates);
  TEST_ASSERT_EQUAL(1, findForecastStart(days, kForecastDays, CivilDate{2026, 11, 21}));
}

void test_forecast_start_across_year_boundary() {
  DayForecast days[kForecastDays];
  const char* dates[] = {"2026-12-30", "2026-12-31", "2027-01-01",
                         "2027-01-02", "2027-01-03", "2027-01-04"};
  setDays(days, dates);
  TEST_ASSERT_EQUAL(2, findForecastStart(days, kForecastDays, CivilDate{2027, 1, 1}));
}

void test_forecast_start_is_capped_at_last_day() {
  DayForecast days[kForecastDays];
  const char* dates[] = {"2026-11-01", "2026-11-02", "2026-11-03",
                         "2026-11-04", "2026-11-05", "2026-11-06"};
  setDays(days, dates);
  TEST_ASSERT_EQUAL(kForecastDays - 1,
                    findForecastStart(days, kForecastDays, CivilDate{2026, 11, 21}));
}

void test_forecast_labels() {
  const CivilDate today{2026, 11, 21};
  ASSERT_STR("Heute", forecastDayLabel("2026-11-21", today));
  ASSERT_STR("Morgen", forecastDayLabel("2026-11-22", today));
  ASSERT_STR("Mo 23.11.", forecastDayLabel("2026-11-23", today));
  ASSERT_STR("Fr 20.11.", forecastDayLabel("2026-11-20", today));
  ASSERT_STR("", forecastDayLabel("", today));
  ASSERT_STR("", forecastDayLabel("kaputt", today));
}

void test_forecast_labels_across_year_and_leap_day() {
  ASSERT_STR("Morgen", forecastDayLabel("2027-01-01", CivilDate{2026, 12, 31}));
  ASSERT_STR("Sa 2.1.", forecastDayLabel("2027-01-02", CivilDate{2026, 12, 31}));
  ASSERT_STR("Morgen", forecastDayLabel("2028-02-29", CivilDate{2028, 2, 28}));
  ASSERT_STR("Mi 1.3.", forecastDayLabel("2028-03-01", CivilDate{2028, 2, 28}));
}

// ====================================================================== Zeitplanung

void test_plausible_time_and_fetch_window() {
  TEST_ASSERT_FALSE(isPlausibleTime(0));
  TEST_ASSERT_FALSE(isPlausibleTime(1700000000));
  TEST_ASSERT_TRUE(isPlausibleTime(1795283100));
  TEST_ASSERT_FALSE(isInFetchWindow(0));
  TEST_ASSERT_FALSE(isInFetchWindow(19));
  TEST_ASSERT_TRUE(isInFetchWindow(20));
  TEST_ASSERT_TRUE(isInFetchWindow(49));
  TEST_ASSERT_FALSE(isInFetchWindow(50));
}

void test_fetch_due_when_never_tried() {
  FetchState s;
  TEST_ASSERT_TRUE(isFetchDue(s, 30, 1795283100));
}

void test_fetch_max_one_try_per_minute() {
  const time_t now = 1795283100;
  FetchState s;
  s.lastTry = now - 59;
  TEST_ASSERT_FALSE(isFetchDue(s, 30, now));  // nie erfolgreich, aber gerade versucht
  s.lastTry = now - 60;
  TEST_ASSERT_TRUE(isFetchDue(s, 30, now));
}

void test_fetch_due_after_interval() {
  const time_t now = 1795283100;
  FetchState s;
  s.lastOk = s.lastTry = now - 29 * 60;
  TEST_ASSERT_FALSE(isFetchDue(s, 30, now));
  s.lastOk = s.lastTry = now - 30 * 60;
  TEST_ASSERT_TRUE(isFetchDue(s, 30, now));
}

void test_fetch_retry_after_failure_ignores_interval() {
  const time_t now = 1795283100;
  FetchState s;
  s.lastOk = now - 5 * 60;      // vor 5 Min. erfolgreich
  s.lastTry = now - 2 * 60;     // danach fehlgeschlagen
  TEST_ASSERT_FALSE(isFetchDue(s, 10, now));  // Intervall noch nicht um
  s.lastOk = now - 11 * 60;
  TEST_ASSERT_TRUE(isFetchDue(s, 10, now));
}

void test_redraw_first_time_always() {
  RedrawPolicy p(5);
  TEST_ASSERT_TRUE(p.shouldRedraw(17, false));
}

void test_redraw_on_aligned_minutes_only_once() {
  RedrawPolicy p(5);
  p.markDrawn(17, true);
  TEST_ASSERT_FALSE(p.shouldRedraw(17, true));
  TEST_ASSERT_FALSE(p.shouldRedraw(18, true));
  TEST_ASSERT_FALSE(p.shouldRedraw(19, true));
  TEST_ASSERT_TRUE(p.shouldRedraw(20, true));
  p.markDrawn(20, true);
  TEST_ASSERT_FALSE(p.shouldRedraw(20, true));  // gleiche Minute, zweiter loop()-Durchlauf
  TEST_ASSERT_FALSE(p.shouldRedraw(21, true));
  TEST_ASSERT_TRUE(p.shouldRedraw(25, true));
}

void test_redraw_at_full_hour_wraparound() {
  RedrawPolicy p(5);
  p.markDrawn(55, true);
  TEST_ASSERT_FALSE(p.shouldRedraw(59, true));
  TEST_ASSERT_TRUE(p.shouldRedraw(0, true));
}

void test_redraw_immediately_when_time_becomes_valid() {
  RedrawPolicy p(5);
  p.markDrawn(0, false);  // Start ohne NTP-Zeit (1970, Minute 0)
  TEST_ASSERT_FALSE(p.shouldRedraw(0, false));
  TEST_ASSERT_TRUE(p.shouldRedraw(43, true));  // Zeit jetzt bekannt, obwohl nicht :45
  p.markDrawn(43, true);
  TEST_ASSERT_FALSE(p.shouldRedraw(44, true));
}

void test_redraw_interval_other_than_five() {
  RedrawPolicy p(3);
  p.markDrawn(1, true);
  TEST_ASSERT_FALSE(p.shouldRedraw(2, true));
  TEST_ASSERT_TRUE(p.shouldRedraw(3, true));
  RedrawPolicy guard(0);  // ungueltiges Intervall -> jede Minute statt Division durch 0
  guard.markDrawn(1, true);
  TEST_ASSERT_TRUE(guard.shouldRedraw(2, true));
}

void test_redraw_interval_is_clamped_to_30() {
  RedrawPolicy p(60);  // wuerde sonst nach dem ersten Zeichnen nie mehr faellig
  p.markDrawn(0, true);
  TEST_ASSERT_FALSE(p.shouldRedraw(15, true));
  TEST_ASSERT_TRUE(p.shouldRedraw(30, true));
  p.markDrawn(30, true);
  TEST_ASSERT_TRUE(p.shouldRedraw(0, true));
}

// ====================================================================== Yahoo-Schlusskurs

static const DailyClose kWeek[] = {
    {1794839400, 6702.15f}, {1794925800, 6688.40f}, {1795012200, 6731.92f},
    {1795098600, 6745.10f}, {1795185000, 6760.55f}};
static const TradingPeriod kFriday{1795185000, 1795208400};  // 14:30-21:00 UTC

void test_yahoo_during_trading_uses_previous_day() {
  const CloseSelection s = selectLastCompletedClose(kWeek, 5, kFriday, 1795185000 + 3600);
  TEST_ASSERT_TRUE(s.ok);
  TEST_ASSERT_EQUAL_FLOAT(6745.10f, s.close);
  TEST_ASSERT_EQUAL(1795098600, (long)s.closeTime);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, (6745.10f / 6731.92f - 1.0f) * 100.0f, s.changePct);
}

void test_yahoo_at_exact_open_counts_as_trading() {
  const CloseSelection s = selectLastCompletedClose(kWeek, 5, kFriday, kFriday.start);
  TEST_ASSERT_EQUAL(1795098600, (long)s.closeTime);
}

void test_yahoo_after_close_uses_today() {
  const CloseSelection s = selectLastCompletedClose(kWeek, 5, kFriday, kFriday.end);
  TEST_ASSERT_TRUE(s.ok);
  TEST_ASSERT_EQUAL_FLOAT(6760.55f, s.close);
  TEST_ASSERT_EQUAL(1795185000, (long)s.closeTime);
}

void test_yahoo_weekend_uses_friday() {
  // Samstag: currentTradingPeriod zeigt weiterhin auf Freitag
  const CloseSelection s = selectLastCompletedClose(kWeek, 5, kFriday, 1795283100);
  TEST_ASSERT_EQUAL(1795185000, (long)s.closeTime);
}

void test_yahoo_premarket_uses_last_bar() {
  // Montag 10:00 UTC: Periode ist schon Montag, letzter Balken aber Freitag
  const TradingPeriod monday{1795444200, 1795467600};
  const CloseSelection s = selectLastCompletedClose(kWeek, 5, monday, 1795444200 - 4 * 3600);
  TEST_ASSERT_EQUAL(1795185000, (long)s.closeTime);
}

void test_yahoo_trading_but_last_bar_is_older() {
  // Handel laeuft, Yahoo hat aber noch keinen heutigen Balken -> letzter ist abgeschlossen
  const CloseSelection s = selectLastCompletedClose(kWeek, 4, kFriday, kFriday.start + 60);
  TEST_ASSERT_EQUAL(1795098600, (long)s.closeTime);
}

void test_yahoo_needs_two_completed_bars() {
  TEST_ASSERT_FALSE(selectLastCompletedClose(kWeek, 1, kFriday, 0).ok);
  TEST_ASSERT_FALSE(selectLastCompletedClose(kWeek, 0, kFriday, 0).ok);
  TEST_ASSERT_FALSE(selectLastCompletedClose(nullptr, 5, kFriday, 0).ok);
  // 2 Balken, der letzte laeuft noch -> nur 1 abgeschlossener
  const DailyClose two[] = {kWeek[3], kWeek[4]};
  TEST_ASSERT_FALSE(selectLastCompletedClose(two, 2, kFriday, kFriday.start + 60).ok);
  TEST_ASSERT_TRUE(selectLastCompletedClose(two, 2, kFriday, kFriday.end + 60).ok);
}

void test_yahoo_without_trading_period_takes_last_bar() {
  const CloseSelection s = selectLastCompletedClose(kWeek, 5, TradingPeriod{}, 1795185000 + 60);
  TEST_ASSERT_EQUAL(1795185000, (long)s.closeTime);
}

void test_yahoo_negative_change() {
  const CloseSelection s = selectLastCompletedClose(kWeek, 2, TradingPeriod{}, 0);
  TEST_ASSERT_TRUE(s.changePct < 0);
  TEST_ASSERT_FLOAT_WITHIN(1e-3f, -0.20516f, s.changePct);
}

void test_yahoo_rejects_zero_or_invalid_previous_close() {
  const DailyClose zeroPrev[] = {{1795098600, 0.0f}, {1795185000, 6760.55f}};
  TEST_ASSERT_FALSE(selectLastCompletedClose(zeroPrev, 2, TradingPeriod{}, 0).ok);
  const DailyClose nanPrev[] = {{1795098600, NAN}, {1795185000, 6760.55f}};
  TEST_ASSERT_FALSE(selectLastCompletedClose(nanPrev, 2, TradingPeriod{}, 0).ok);
  const DailyClose infClose[] = {{1795098600, 6745.1f}, {1795185000, INFINITY}};
  TEST_ASSERT_FALSE(selectLastCompletedClose(infClose, 2, TradingPeriod{}, 0).ok);
}

void test_interval_elapsed_ignores_retry_wait() {
  const time_t now = 1795283100;
  FetchState s;
  TEST_ASSERT_TRUE(isIntervalElapsed(s, 30, now));
  s.lastTry = now;  // gerade versucht, nie erfolgreich
  TEST_ASSERT_TRUE(isIntervalElapsed(s, 30, now));
  TEST_ASSERT_FALSE(isFetchDue(s, 30, now));
  s.lastOk = now - 29 * 60;
  TEST_ASSERT_FALSE(isIntervalElapsed(s, 30, now));
}

// ====================================================================== UV / Pollen

void test_uv_category_uses_rounded_who_scale() {
  ASSERT_STR("niedrig", uvCategory(0.0f));
  ASSERT_STR("niedrig", uvCategory(2.49f));
  ASSERT_STR("mässig", uvCategory(2.5f));  // gerundet 3 (half-up)
  ASSERT_STR("mässig", uvCategory(5.4f));
  ASSERT_STR("hoch", uvCategory(6.0f));
  ASSERT_STR("hoch", uvCategory(7.4f));
  ASSERT_STR("sehr hoch", uvCategory(8.0f));
  ASSERT_STR("sehr hoch", uvCategory(10.4f));
  ASSERT_STR("extrem", uvCategory(10.5f));
  ASSERT_STR("-", uvCategory(NAN));
}

void test_pollen_level_thresholds_per_type() {
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Birch, NAN) == PollenLevel::None);
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Birch, 0.9f) == PollenLevel::None);
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Birch, 1.0f) == PollenLevel::Weak);
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Birch, 9.9f) == PollenLevel::Weak);
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Birch, 10.0f) == PollenLevel::Moderate);
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Alder, 70.0f) == PollenLevel::Strong);
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Alder, 300.0f) == PollenLevel::VeryStrong);
  // Gräser: tiefere Schwellen als Bäume
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Grass, 20.0f) == PollenLevel::Moderate);
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Grass, 50.0f) == PollenLevel::Strong);
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Grass, 150.0f) == PollenLevel::VeryStrong);
  // Kräuter (Beifuss, Ambrosia): noch tiefer
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Ragweed, 6.0f) == PollenLevel::Moderate);
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Mugwort, 15.0f) == PollenLevel::Strong);
  TEST_ASSERT_TRUE(pollenLevel(PollenType::Mugwort, 50.0f) == PollenLevel::VeryStrong);
}

void test_pollen_texts() {
  ASSERT_STR("keine", pollenLevelText(PollenLevel::None));
  ASSERT_STR("schwach", pollenLevelText(PollenLevel::Weak));
  ASSERT_STR("mässig", pollenLevelText(PollenLevel::Moderate));
  ASSERT_STR("stark", pollenLevelText(PollenLevel::Strong));
  ASSERT_STR("sehr stark", pollenLevelText(PollenLevel::VeryStrong));
  ASSERT_STR("Erle", pollenName(PollenType::Alder));
  ASSERT_STR("Birke", pollenName(PollenType::Birch));
  ASSERT_STR("Gräser", pollenName(PollenType::Grass));
  ASSERT_STR("Beifuss", pollenName(PollenType::Mugwort));
  ASSERT_STR("Ambrosia", pollenName(PollenType::Ragweed));
}

void test_strongest_pollen_compares_levels_not_raw_values() {
  PollenData p;
  p.dailyMax[static_cast<int>(PollenType::Birch)] = 40.0f;  // mässig
  p.dailyMax[static_cast<int>(PollenType::Grass)] = 60.0f;  // stark (trotz kleinerem Abstand)
  PollenSummary s = strongestPollen(p);
  TEST_ASSERT_TRUE(s.level == PollenLevel::Strong);
  TEST_ASSERT_TRUE(s.type == PollenType::Grass);

  // Gleichstand: erste Art in Aufzählungsreihenfolge
  PollenData tie;
  tie.dailyMax[static_cast<int>(PollenType::Alder)] = 12.0f;
  tie.dailyMax[static_cast<int>(PollenType::Birch)] = 60.0f;
  s = strongestPollen(tie);
  TEST_ASSERT_TRUE(s.level == PollenLevel::Moderate);
  TEST_ASSERT_TRUE(s.type == PollenType::Alder);

  PollenData none;  // alles NAN
  TEST_ASSERT_TRUE(strongestPollen(none).level == PollenLevel::None);
}

// ====================================================================== OeV

static Departure dep(const char* cat, const char* line, const char* to, time_t ts, int delay) {
  Departure d;
  strcpy(d.category, cat);
  strcpy(d.line, line);
  strcpy(d.destination, to);
  d.scheduled = ts;
  d.delayMin = delay;
  return d;
}

void test_transit_select_skips_departed_and_too_close() {
  const time_t now = 1795289400;  // 20:30 MEZ
  TransitData t;
  t.valid = true;
  t.departures[t.count++] = dep("B", "34", "A", now - 120, 0);     // weg
  t.departures[t.count++] = dep("B", "34", "B", now + 60, 0);      // in 1 Min.: zu knapp
  t.departures[t.count++] = dep("B", "34", "C", now - 60, 3);      // 2 Min. Verspätung: noch da
  t.departures[t.count++] = dep("B", "34", "D", now + 5 * 60, 0);
  t.departures[t.count++] = dep("B", "34", "E", now + 9 * 60, 0);
  int idx[2];
  TEST_ASSERT_EQUAL(2, selectUpcoming(t, now, 2, 2, idx));
  TEST_ASSERT_EQUAL(2, idx[0]);
  TEST_ASSERT_EQUAL(3, idx[1]);
  // ohne Fussweg zählt auch die Abfahrt in 1 Min.
  TEST_ASSERT_EQUAL(2, selectUpcoming(t, now, 0, 2, idx));
  TEST_ASSERT_EQUAL(1, idx[0]);
  TEST_ASSERT_EQUAL(2, idx[1]);
}

void test_transit_select_handles_invalid_and_exhausted_data() {
  int idx[2] = {-1, -1};
  TransitData invalid;
  TEST_ASSERT_EQUAL(0, selectUpcoming(invalid, 0, 0, 2, idx));
  TransitData t;
  t.valid = true;
  t.departures[t.count++] = dep("B", "34", "A", 1000, 0);
  TEST_ASSERT_EQUAL(0, selectUpcoming(t, 5000, 0, 2, idx));
  TEST_ASSERT_EQUAL(1, selectUpcoming(t, 0, 0, 2, idx));
  TEST_ASSERT_EQUAL(1000 + 120, effectiveDeparture(dep("B", "1", "x", 1000, 2)));
}

void test_transit_line_label_and_destination_helpers() {
  ASSERT_STR("34", lineLabel(dep("B", "34", "", 0, 0)));
  ASSERT_STR("9", lineLabel(dep("T", "9", "", 0, 0)));
  ASSERT_STR("S7", lineLabel(dep("S", "7", "", 0, 0)));
  ASSERT_STR("IR15", lineLabel(dep("IR", "15", "", 0, 0)));
  ASSERT_STR("12", lineLabel(dep("", "12", "", 0, 0)));

  ASSERT_STR("Hirzenfeld", stripPrefix("Zollikofen, Hirzenfeld", "Zollikofen, "));
  ASSERT_STR("Unterzollikofen, Bahnhof", stripPrefix("Unterzollikofen, Bahnhof", "Zollikofen, "));
  ASSERT_STR("Zollikofen, ", stripPrefix("Zollikofen, ", "Zollikofen, "));  // nie leer
  ASSERT_STR("Bern", stripPrefix("Bern", ""));
  ASSERT_STR("Bern", stripPrefix("Bern", nullptr));
  ASSERT_STR("", stripPrefix(nullptr, "x"));

  ASSERT_STR("Unterzollikofen", beforeComma("Unterzollikofen, Bahnhof"));
  ASSERT_STR("Bern", beforeComma("Bern"));
  ASSERT_STR("", beforeComma(nullptr));
}

// ====================================================================== SCD41-Protokoll

void test_scd41_crc8_matches_datasheet_example() {
  const uint8_t beef[] = {0xBE, 0xEF};
  TEST_ASSERT_EQUAL_HEX8(0x92, scd41::crc8(beef, 2));  // Beispiel aus dem Sensirion-Datenblatt
  const uint8_t co2[] = {0x01, 0xF4};
  TEST_ASSERT_EQUAL_HEX8(0x33, scd41::crc8(co2, 2));
}

void test_scd41_encodes_commands_with_and_without_argument() {
  uint8_t buf[5] = {};
  TEST_ASSERT_EQUAL(2, (int)scd41::encodeCommand(scd41::kCmdStartPeriodicMeasurement, buf));
  TEST_ASSERT_EQUAL_HEX8(0x21, buf[0]);
  TEST_ASSERT_EQUAL_HEX8(0xB1, buf[1]);
  // Hoehe 560 m = 0x0230, CRC 0x9D
  TEST_ASSERT_EQUAL(5, (int)scd41::encodeCommandWithArgument(scd41::kCmdSetSensorAltitude, 560, buf));
  const uint8_t expected[] = {0x24, 0x27, 0x02, 0x30, 0x9D};
  TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, buf, 5);
}

void test_scd41_temperature_offset_word() {
  TEST_ASSERT_EQUAL_HEX16(0x05DA, scd41::temperatureOffsetWord(4.0f));  // Werkseinstellung
  TEST_ASSERT_EQUAL_HEX16(0x0463, scd41::temperatureOffsetWord(3.0f));
  TEST_ASSERT_EQUAL_HEX16(0x0000, scd41::temperatureOffsetWord(-2.0f));  // begrenzt
  TEST_ASSERT_EQUAL_HEX16(0x0000, scd41::temperatureOffsetWord(NAN));
  TEST_ASSERT_EQUAL_HEX16(scd41::temperatureOffsetWord(20.0f), scd41::temperatureOffsetWord(99.0f));
}

void test_scd41_decodes_data_ready_status() {
  bool ready = true;
  const uint8_t notReady[] = {0x80, 0x00, 0xA2};
  TEST_ASSERT_TRUE(scd41::decodeDataReady(notReady, ready));
  TEST_ASSERT_FALSE(ready);  // untere 11 Bit = 0
  const uint8_t isReady[] = {0x80, 0x06, 0x04};
  TEST_ASSERT_TRUE(scd41::decodeDataReady(isReady, ready));
  TEST_ASSERT_TRUE(ready);
  const uint8_t badCrc[] = {0x80, 0x06, 0x05};
  TEST_ASSERT_FALSE(scd41::decodeDataReady(badCrc, ready));
}

void test_scd41_decodes_measurement_datasheet_example() {
  // Datenblatt: 500 ppm, 25 °C, 37 % rF
  const uint8_t raw[] = {0x01, 0xF4, 0x33, 0x66, 0x67, 0xA2, 0x5E, 0xB9, 0x3C};
  scd41::Measurement m;
  TEST_ASSERT_TRUE(scd41::decodeMeasurement(raw, m));
  TEST_ASSERT_EQUAL(500, m.co2);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 25.0f, m.temperature);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 37.0f, m.humidity);
}

void test_scd41_rejects_crc_errors_and_zero_co2() {
  scd41::Measurement m;
  m.co2 = 123;
  uint8_t raw[] = {0x01, 0xF4, 0x33, 0x66, 0x67, 0xA2, 0x5E, 0xB9, 0x3C};
  raw[7] ^= 0x01;  // Feuchte-Wort verfaelscht
  TEST_ASSERT_FALSE(scd41::decodeMeasurement(raw, m));
  TEST_ASSERT_EQUAL(123, m.co2);  // unveraendert
  const uint8_t zero[] = {0x00, 0x00, 0x81, 0x66, 0x67, 0xA2, 0x5E, 0xB9, 0x3C};
  TEST_ASSERT_EQUAL_HEX8(0x81, scd41::crc8(zero, 2));
  TEST_ASSERT_FALSE(scd41::decodeMeasurement(zero, m));  // CO2 0 = ungueltig
}

void test_co2_category_thresholds() {
  ASSERT_STR("-", co2Category(0));
  ASSERT_STR("gut", co2Category(420));
  ASSERT_STR("gut", co2Category(999));
  ASSERT_STR("lüften", co2Category(1000));
  ASSERT_STR("lüften", co2Category(1999));
  ASSERT_STR("schlecht", co2Category(2000));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_formatNumber_large_values_are_not_truncated);
  RUN_TEST(test_yahoo_rejects_zero_or_invalid_previous_close);
  RUN_TEST(test_interval_elapsed_ignores_retry_wait);
  RUN_TEST(test_formatNumber_groups_thousands_with_apostrophe);
  RUN_TEST(test_formatNumber_negative_values);
  RUN_TEST(test_formatNumber_rounding_can_add_a_group);
  RUN_TEST(test_formatNumber_small_negative_rounds_to_minus_zero);
  RUN_TEST(test_formatNumber_nan);
  RUN_TEST(test_formatPercent_sign_and_two_decimals);
  RUN_TEST(test_parse_and_format_iso_date);
  RUN_TEST(test_weekday_of_known_dates);
  RUN_TEST(test_addDays_across_month_year_and_leap_day);
  RUN_TEST(test_compactDate_german);
  RUN_TEST(test_month_short_names);
  RUN_TEST(test_short_names_and_out_of_range);
  RUN_TEST(test_weather_text_for_all_groups);
  RUN_TEST(test_weather_icon_mapping);
  RUN_TEST(test_forecast_starts_today_when_fetched_today);
  RUN_TEST(test_forecast_skips_yesterday_after_midnight);
  RUN_TEST(test_forecast_start_across_year_boundary);
  RUN_TEST(test_forecast_start_is_capped_at_last_day);
  RUN_TEST(test_forecast_labels);
  RUN_TEST(test_forecast_labels_across_year_and_leap_day);
  RUN_TEST(test_plausible_time_and_fetch_window);
  RUN_TEST(test_fetch_due_when_never_tried);
  RUN_TEST(test_fetch_max_one_try_per_minute);
  RUN_TEST(test_fetch_due_after_interval);
  RUN_TEST(test_fetch_retry_after_failure_ignores_interval);
  RUN_TEST(test_redraw_first_time_always);
  RUN_TEST(test_redraw_on_aligned_minutes_only_once);
  RUN_TEST(test_redraw_at_full_hour_wraparound);
  RUN_TEST(test_redraw_immediately_when_time_becomes_valid);
  RUN_TEST(test_redraw_interval_other_than_five);
  RUN_TEST(test_redraw_interval_is_clamped_to_30);
  RUN_TEST(test_yahoo_during_trading_uses_previous_day);
  RUN_TEST(test_yahoo_at_exact_open_counts_as_trading);
  RUN_TEST(test_yahoo_after_close_uses_today);
  RUN_TEST(test_yahoo_weekend_uses_friday);
  RUN_TEST(test_yahoo_premarket_uses_last_bar);
  RUN_TEST(test_yahoo_trading_but_last_bar_is_older);
  RUN_TEST(test_yahoo_needs_two_completed_bars);
  RUN_TEST(test_yahoo_without_trading_period_takes_last_bar);
  RUN_TEST(test_yahoo_negative_change);
  RUN_TEST(test_uv_category_uses_rounded_who_scale);
  RUN_TEST(test_pollen_level_thresholds_per_type);
  RUN_TEST(test_pollen_texts);
  RUN_TEST(test_strongest_pollen_compares_levels_not_raw_values);
  RUN_TEST(test_transit_select_skips_departed_and_too_close);
  RUN_TEST(test_transit_select_handles_invalid_and_exhausted_data);
  RUN_TEST(test_transit_line_label_and_destination_helpers);
  RUN_TEST(test_scd41_crc8_matches_datasheet_example);
  RUN_TEST(test_scd41_encodes_commands_with_and_without_argument);
  RUN_TEST(test_scd41_temperature_offset_word);
  RUN_TEST(test_scd41_decodes_data_ready_status);
  RUN_TEST(test_scd41_decodes_measurement_datasheet_example);
  RUN_TEST(test_scd41_rejects_crc_errors_and_zero_co2);
  RUN_TEST(test_co2_category_thresholds);
  return UNITY_END();
}
