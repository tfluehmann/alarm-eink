// Layout-Tests der Widgets mit aufzeichnender Fake-Zeichenflaeche.

#include <unity.h>

#include <cmath>
#include <cstring>
#include <set>
#include <string>

#include "../support/FakeCanvas.h"
#include "../support/Fakes.h"
#include "core/Models.h"
#include "ui/Layout.h"
#include "ui/Screen.h"
#include "ui/WeatherIcons.h"
#include "ui/Widgets.h"

using namespace dash;
using fake::Op;

void setUp() {}
void tearDown() {}

// Sa 21.11.2026 18:45 MEZ (= 17:45 UTC)
static const time_t kNow = 1795283100;
static const long kThu1430 = 1795098600;

struct Fixture {
  fake::Clock clock{kNow};
  struct tm local = clock.toLocal(kNow);
  RenderContext ctx{local, true, clock, kNow};
  fake::Canvas canvas;
};

static WeatherData sampleWeather() {
  WeatherData w;
  w.valid = true;
  w.currentTemp = 3.4f;
  w.currentCode = 3;
  const char* dates[] = {"2026-11-20", "2026-11-21", "2026-11-22",
                         "2026-11-23", "2026-11-24", "2026-11-25"};
  const int codes[] = {61, 3, 0, 71, 95, 45};
  const float tmax[] = {7.8f, 6.4f, 8.2f, 1.5f, 4.0f, 2.6f};
  const float tmin[] = {2.1f, -0.6f, -2.4f, -3.5f, 0.4f, -1.2f};
  const int rain[] = {85, 20, 0, 70, 90, -1};
  for (int i = 0; i < kForecastDays; i++) {
    strcpy(w.days[i].date, dates[i]);
    w.days[i].code = codes[i];
    w.days[i].tmax = tmax[i];
    w.days[i].tmin = tmin[i];
    w.days[i].rain = rain[i];
  }
  // heute (21.11.)
  strcpy(w.days[1].sunrise, "07:41");
  strcpy(w.days[1].sunset, "16:49");
  w.days[1].uvMax = 1.7f;
  return w;
}

static PollenData pollenWith(PollenType type, float value);
static TransitData sampleTransit();
static IndoorData sampleIndoor();

static void assertText(const fake::Canvas& c, const char* text, int x, int y, Font font,
                       Align align, Color color) {
  const Op* op = c.findText(text);
  TEST_ASSERT_NOT_NULL_MESSAGE(op, text);
  TEST_ASSERT_EQUAL_MESSAGE(x, op->x, text);
  TEST_ASSERT_EQUAL_MESSAGE(y, op->y, text);
  TEST_ASSERT_TRUE_MESSAGE(op->font == font, text);
  TEST_ASSERT_TRUE_MESSAGE(op->align == align, text);
  TEST_ASSERT_TRUE_MESSAGE(op->color == color, text);
}

// ====================================================================== Uhr

void test_clock_without_valid_time_shows_placeholder() {
  Fixture f;
  RenderContext ctx{f.local, false, f.clock};
  WeatherData w = sampleWeather();
  ClockWidget(w, "Bern").draw(f.canvas, ctx);
  assertText(f.canvas, "--:--", 12, 104, Font::Logisoso92Digits, Align::Left, Color::Black);
  assertText(f.canvas, "Warte auf Zeit / WLAN ...", 14, 140, Font::HelvB18, Align::Left,
             Color::Black);
  TEST_ASSERT_EQUAL(2, (int)f.canvas.texts().size());  // kein Wetter ohne Zeit
}

void test_clock_shows_time_date_and_current_weather() {
  Fixture f;
  f.canvas.charWidth = 9;
  WeatherData w = sampleWeather();
  ClockWidget(w, "Bern").draw(f.canvas, f.ctx);
  assertText(f.canvas, "18:45", 12, 104, Font::Logisoso92Digits, Align::Left, Color::Black);
  assertText(f.canvas, "Sa. 21. Nov 26", 14, 140, Font::HelvB24, Align::Left, Color::Black);
  assertText(f.canvas, "Bern · 3.4 °C · Bedeckt", 14, 168, Font::HelvB18, Align::Left,
             Color::Black);
}

void test_clock_pads_hours_and_minutes() {
  Fixture f;
  f.ctx.local.tm_hour = 7;
  f.ctx.local.tm_min = 5;
  WeatherData w;
  ClockWidget(w, "Bern").draw(f.canvas, f.ctx);
  TEST_ASSERT_NOT_NULL(f.canvas.findText("07:05"));
}

void test_clock_long_weather_line_drops_location_to_stay_in_left_column() {
  // Platz: 276 - 14 = 262 px. Fake: 11 px pro Byte.
  // "Bern · 3.4 °C · Bedeckt" = 27 Bytes = 297 px -> zu breit (auch in HelvB14)
  // "3.4 °C · Bedeckt" = 19 Bytes = 209 px -> passt
  Fixture f;
  f.canvas.charWidth = 11;
  WeatherData w = sampleWeather();
  ClockWidget(w, "Bern").draw(f.canvas, f.ctx);
  assertText(f.canvas, "3.4 °C · Bedeckt", 14, 168, Font::HelvB14, Align::Left, Color::Black);
  TEST_ASSERT_NULL(f.canvas.findText("Bern · 3.4 °C · Bedeckt"));
  TEST_ASSERT_EQUAL(262, layout::kCurrentWeatherMaxWidth);
  TEST_ASSERT_EQUAL(layout::kLeftColumnRight - layout::kDateX, layout::kCurrentWeatherMaxWidth);
}

void test_clock_weather_line_fits_with_location_by_default() {
  Fixture f;
  f.canvas.charWidth = 9;  // 27 Bytes = 243 px <= 262 px
  WeatherData w = sampleWeather();
  ClockWidget(w, "Bern").draw(f.canvas, f.ctx);
  assertText(f.canvas, "Bern · 3.4 °C · Bedeckt", 14, 168, Font::HelvB18, Align::Left,
             Color::Black);
}

void test_layout_left_and_middle_columns() {
  using namespace layout;
  // Linke Spalte: Uhr ("00:00" = 264 px) und laengstes Datum (226 px, HelvB24) passen
  TEST_ASSERT_TRUE(kClockX + 264 <= kLeftColumnRight);
  TEST_ASSERT_TRUE(kDateX + 226 <= kLeftColumnRight);
  // Uhr oben mit Rand, dann Datum, Wetter, zwei OeV-Zeilen untereinander ohne Ueberlappung
  TEST_ASSERT_TRUE(kClockBaseline - 92 >= 10);
  TEST_ASSERT_TRUE(kClockBaseline + 10 <= kDateBaseline - 18);
  TEST_ASSERT_TRUE(kDateBaseline + 5 < kCurrentWeatherBaseline - 13);
  TEST_ASSERT_TRUE(kCurrentWeatherBaseline + 4 < kTransitFirstBaseline - 14);
  TEST_ASSERT_TRUE(kTransitFirstBaseline + (kTransitRows - 1) * kTransitLineHeight + 4 <
                   kForecastTop);
  TEST_ASSERT_EQUAL(kDateX, kTransitX);
  TEST_ASSERT_EQUAL(kLeftColumnRight, kTransitRight);
  // Mittlere Spalte rechts davon und vor der Trennlinie
  TEST_ASSERT_TRUE(kLeftColumnRight + 20 <= kMidX);
  TEST_ASSERT_TRUE(kMidRight + 10 <= kDividerX);
  // Raumklima oben, darunter Sonne/UV/Pollen, alles ueber der roten Prognose-Linie
  TEST_ASSERT_TRUE(kIndoorLabelBaseline + 4 < kIndoorCo2Baseline - 42);
  TEST_ASSERT_TRUE(kIndoorCo2Baseline + 4 < kIndoorTempBaseline - 13);
  TEST_ASSERT_TRUE(kIndoorTempBaseline + 4 < kIndoorHumidityBaseline - 13);
  TEST_ASSERT_TRUE(kIndoorHumidityBaseline + 4 < kOutdoorFirstBaseline - 14);
  // breiteste Bezeichnung ("Luftf." = 72 px) endet vor der Wertspalte
  TEST_ASSERT_TRUE(kMidX + 72 + 8 <= kMidValueX);
  TEST_ASSERT_EQUAL(kMidValueX, kOutdoorValueX);
  TEST_ASSERT_TRUE(kOutdoorFirstBaseline + 2 * kOutdoorLineHeight + 4 < kForecastTop);
  TEST_ASSERT_EQUAL(kMidX, kOutdoorLabelX);
}

// ====================================================================== Kurse

void test_bitcoin_without_data() {
  Fixture f;
  BitcoinData b;
  BitcoinWidget(b, 6).draw(f.canvas, f.ctx);
  assertText(f.canvas, "Bitcoin", 574, 34, Font::HelvB14, Align::Left, Color::Accent);
  assertText(f.canvas, "keine Daten", 870, 34, Font::HelvR18, Align::Right, Color::Black);
  TEST_ASSERT_EQUAL(2, (int)f.canvas.texts().size());
}

void test_bitcoin_with_data() {
  Fixture f;
  BitcoinData b;
  b.valid = true;
  b.usd = 98765.43f;
  b.chf = 87654.32f;
  b.change24h = -1.2345f;
  BitcoinWidget(b, 6).draw(f.canvas, f.ctx);
  assertText(f.canvas, "$ 98'765", 870, 34, Font::HelvB24, Align::Right, Color::Black);
  assertText(f.canvas, "CHF 87'654   -1.23 % (24h)", 574, 56, Font::HelvR14, Align::Left,
             Color::Black);
}

void test_bitcoin_without_24h_change() {
  Fixture f;
  BitcoinData b;
  b.valid = true;
  b.usd = 45000;
  b.chf = 40100.5f;
  BitcoinWidget(b, 6).draw(f.canvas, f.ctx);
  TEST_ASSERT_NOT_NULL(f.canvas.findText("CHF 40'100"));  // .5 -> gerade gerundet
  TEST_ASSERT_FALSE(f.canvas.hasTextContaining("24h"));
}

void test_quote_without_data() {
  Fixture f;
  QuoteData q;
  QuoteWidget(q, 82, "S&P 500", "").draw(f.canvas, f.ctx);
  assertText(f.canvas, "S&P 500", 574, 110, Font::HelvB14, Align::Left, Color::Accent);
  assertText(f.canvas, "keine Daten", 870, 110, Font::HelvR18, Align::Right, Color::Black);
}

void test_quote_with_data_and_local_close_day() {
  Fixture f;
  QuoteData q;
  q.valid = true;
  q.close = 2650.4f;
  q.changePct = 0.966f;
  q.closeTime = kThu1430;  // Do 19.11. 14:30 UTC
  QuoteWidget(q, 158, "Gold (Unze)", "$ ").draw(f.canvas, f.ctx);
  assertText(f.canvas, "Gold (Unze)", 574, 186, Font::HelvB14, Align::Left, Color::Accent);
  assertText(f.canvas, "$ 2'650.40", 870, 186, Font::HelvB24, Align::Right, Color::Black);
  assertText(f.canvas, "+0.97 %   Schluss Do 19.11.", 574, 208, Font::HelvR14, Align::Left,
             Color::Black);
}

void test_quote_close_day_uses_local_timezone() {
  // Balken 23:30 UTC am Do = Fr 00:30 MEZ
  Fixture f;
  QuoteData q;
  q.valid = true;
  q.close = 1;
  q.changePct = -0.5f;
  q.closeTime = kThu1430 + 9 * 3600;
  QuoteWidget(q, 82, "S&P 500", "").draw(f.canvas, f.ctx);
  TEST_ASSERT_NOT_NULL(f.canvas.findText("-0.50 %   Schluss Fr 20.11."));
  TEST_ASSERT_NOT_NULL(f.canvas.findText("1.00"));
}

void test_bitcoin_missing_chf_shows_placeholder() {
  Fixture f;
  BitcoinData b;
  b.valid = true;
  b.usd = 98765.43f;  // chf bleibt NAN
  b.change24h = 1.5f;
  BitcoinWidget(b, 6).draw(f.canvas, f.ctx);
  TEST_ASSERT_NOT_NULL(f.canvas.findText("CHF -   +1.50 % (24h)"));
  TEST_ASSERT_FALSE(f.canvas.hasTextContaining("nan"));
}

void test_market_blocks_are_stacked_76px_apart() {
  TEST_ASSERT_EQUAL(6, layout::marketBlockY(0));
  TEST_ASSERT_EQUAL(82, layout::marketBlockY(1));
  TEST_ASSERT_EQUAL(158, layout::marketBlockY(2));
  // Zusatzzeile des letzten Blocks (Grundlinie y0+50) endet neben der Trennlinie
  TEST_ASSERT_TRUE(layout::marketBlockY(layout::kMarketBlocks - 1) + 50 <=
                   layout::kDividerY + layout::kDividerH);
}

// ====================================================================== Prognose

void test_forecast_without_data_shows_loading_text() {
  Fixture f;
  WeatherData w;
  ForecastWidget(w).draw(f.canvas, f.ctx);
  TEST_ASSERT_EQUAL(1, f.canvas.count(Op::Rect, Color::Accent));
  const Op& line = f.canvas.ops[0];
  TEST_ASSERT_EQUAL(12, line.x);
  TEST_ASSERT_EQUAL(244, line.y);
  TEST_ASSERT_EQUAL(856, line.a);
  TEST_ASSERT_EQUAL(3, line.b);
  assertText(f.canvas, "Wetterdaten werden geladen ...", 440, 390, Font::HelvR18, Align::Center,
             Color::Black);
}

void test_forecast_five_columns_starting_today() {
  Fixture f;
  WeatherData w = sampleWeather();  // erster Tag = gestern
  ForecastWidget(w).draw(f.canvas, f.ctx);

  assertText(f.canvas, "Heute", 88, 284, Font::HelvB18, Align::Center, Color::Accent);
  assertText(f.canvas, "Morgen", 264, 284, Font::HelvB18, Align::Center, Color::Accent);
  assertText(f.canvas, "Mo 23.11.", 440, 284, Font::HelvB18, Align::Center, Color::Accent);
  assertText(f.canvas, "Di 24.11.", 616, 284, Font::HelvB18, Align::Center, Color::Accent);
  assertText(f.canvas, "Mi 25.11.", 792, 284, Font::HelvB18, Align::Center, Color::Accent);
  TEST_ASSERT_FALSE(f.canvas.hasTextContaining("20.11."));

  assertText(f.canvas, "6° / -1°", 88, 468, Font::HelvB18, Align::Center, Color::Black);
  assertText(f.canvas, "Regen 20 %", 88, 496, Font::HelvR12, Align::Center, Color::Black);
  assertText(f.canvas, "Bedeckt", 88, 432, Font::HelvR12, Align::Center, Color::Black);
  assertText(f.canvas, "Klar", 264, 432, Font::HelvR12, Align::Center, Color::Black);
  assertText(f.canvas, "Gewitter", 616, 432, Font::HelvR12, Align::Center, Color::Black);
  TEST_ASSERT_NOT_NULL(f.canvas.findText("Regen 0 %"));
  // letzter Tag ohne Regenwahrscheinlichkeit -> keine Zeile
  int rainLines = 0;
  for (const Op* t : f.canvas.texts())
    if (t->text.rfind("Regen ", 0) == 0 && t->text.find('%') != std::string::npos) rainLines++;
  TEST_ASSERT_EQUAL(4, rainLines);

  // 4 rote Spaltentrenner
  TEST_ASSERT_EQUAL(4, f.canvas.count(Op::VLine, Color::Accent));
  std::set<int> xs;
  for (const auto& op : f.canvas.ops)
    if (op.kind == Op::VLine) {
      xs.insert(op.x);
      TEST_ASSERT_EQUAL(262, op.y);
      TEST_ASSERT_EQUAL(250, op.b);
    }
  TEST_ASSERT_TRUE((xs == std::set<int>{176, 352, 528, 704}));
}

void test_forecast_with_fewer_days_after_start() {
  // Alle Tage in der Vergangenheit -> nur noch der letzte wird gezeigt
  Fixture f;
  WeatherData w = sampleWeather();
  f.ctx.local.tm_mon = 11;  // 21.12.2026
  ForecastWidget(w).draw(f.canvas, f.ctx);
  TEST_ASSERT_NOT_NULL(f.canvas.findText("Mi 25.11."));
  TEST_ASSERT_EQUAL(0, f.canvas.count(Op::VLine));
}

void test_forecast_missing_temperatures_show_placeholder() {
  Fixture f;
  WeatherData w = sampleWeather();
  w.days[1].tmax = NAN;  // Heute
  w.days[2].tmin = NAN;  // Morgen
  ForecastWidget(w).draw(f.canvas, f.ctx);
  TEST_ASSERT_NOT_NULL(f.canvas.findText("-° / -1°"));
  TEST_ASSERT_NOT_NULL(f.canvas.findText("8° / -°"));
  TEST_ASSERT_FALSE(f.canvas.hasTextContaining("nan"));
}

void test_clock_missing_current_temperature_shows_placeholder() {
  Fixture f;
  WeatherData w = sampleWeather();
  w.currentTemp = NAN;
  ClockWidget(w, "Bern").draw(f.canvas, f.ctx);
  TEST_ASSERT_NOT_NULL(f.canvas.findText("Bern · - °C · Bedeckt"));
}

// ====================================================================== Status

void test_status_disconnected() {
  Fixture f;
  fake::Network net;
  net.connected = false;
  fake::Freshness fresh;
  fresh.newest = kNow;
  StatusWidget(net, fresh).draw(f.canvas, f.ctx);
  assertText(f.canvas, "WLAN getrennt", 874, 524, Font::HelvR08, Align::Right, Color::Black);
}

void test_status_without_any_data_draws_nothing() {
  Fixture f;
  fake::Network net;
  fake::Freshness fresh;
  StatusWidget(net, fresh).draw(f.canvas, f.ctx);
  TEST_ASSERT_EQUAL(0, (int)f.canvas.ops.size());
}

void test_status_shows_local_time_of_newest_data() {
  Fixture f;
  fake::Network net;
  fake::Freshness fresh;
  fresh.newest = kNow - 5 * 60;  // 17:40 UTC = 18:40 MEZ
  StatusWidget(net, fresh).draw(f.canvas, f.ctx);
  assertText(f.canvas, "Daten 18:40", 874, 524, Font::HelvR08, Align::Right, Color::Black);
}

// ====================================================================== Icons

static fake::Canvas iconFor(int code) {
  fake::Canvas c;
  drawWeatherIcon(c, 100, 100, 100, code);
  return c;
}

void test_icons_are_black_and_white_only() {
  const int codes[] = {0, 1, 3, 45, 51, 63, 73, 95, -1};
  for (int code : codes) {
    fake::Canvas c = iconFor(code);
    TEST_ASSERT_TRUE(c.ops.size() > 0);
    for (const auto& op : c.ops) TEST_ASSERT_TRUE(op.color != Color::Accent);
  }
}

void test_icon_sun_and_cloud_shapes() {
  fake::Canvas sun = iconFor(0);
  TEST_ASSERT_EQUAL(1, sun.count(Op::Circle));
  TEST_ASSERT_EQUAL(8 * 9, sun.count(Op::Line));  // 8 Strahlen, je 3x3 Linien
  TEST_ASSERT_EQUAL(20, sun.ops[0].a);            // Radius = 0.2 * 100

  fake::Canvas cloud = iconFor(3);
  TEST_ASSERT_EQUAL(3, cloud.count(Op::Circle, Color::Black));
  TEST_ASSERT_EQUAL(3, cloud.count(Op::Circle, Color::White));  // Innenflaeche
  TEST_ASSERT_EQUAL(0, cloud.count(Op::Line));
}

void test_icon_precipitation_variants() {
  TEST_ASSERT_EQUAL(3 * 9, iconFor(61).count(Op::Line));      // leichter Regen: 3 Tropfen
  TEST_ASSERT_EQUAL(4 * 9, iconFor(63).count(Op::Line));      // starker Regen: 4 Tropfen
  TEST_ASSERT_EQUAL(3 * 3 * 9, iconFor(71).count(Op::Line));  // 3 Flocken a 3 Striche
  fake::Canvas thunder = iconFor(95);
  TEST_ASSERT_EQUAL(2, thunder.count(Op::Triangle));
  TEST_ASSERT_EQUAL(0, thunder.count(Op::Line));
  fake::Canvas fog = iconFor(45);
  TEST_ASSERT_EQUAL(3 * 9, fog.count(Op::Line));
}

void test_icon_geometry_matches_original_truncation() {
  // Sonne bei Code 0: Strahl nach rechts von (cx+30, cy) bis (cx+46, cy)
  fake::Canvas sun = iconFor(0);
  const Op* ray = nullptr;
  for (const auto& op : sun.ops)
    if (op.kind == Op::Line && op.y == 100 && op.b == 100 && op.x > 100) {
      ray = &op;
      break;
    }
  TEST_ASSERT_NOT_NULL(ray);
  TEST_ASSERT_EQUAL(129, ray->x);  // dx = -1 der 3 px dicken Linie
  TEST_ASSERT_EQUAL(145, ray->a);
}

// ====================================================================== Bildschirm

void test_screen_clears_white_then_draws_widgets_in_order() {
  Fixture f;
  WeatherData w;
  BitcoinData b;
  RectWidget divider(548, 22, 2, 205, Color::Accent);
  BitcoinWidget btc(b, 6);
  Screen s;
  s.add(divider);
  s.add(btc);
  s.draw(f.canvas, f.ctx);
  TEST_ASSERT_TRUE(f.canvas.ops[0].kind == Op::FillScreen);
  TEST_ASSERT_TRUE(f.canvas.ops[0].color == Color::White);
  TEST_ASSERT_TRUE(f.canvas.ops[1].kind == Op::Rect);
  TEST_ASSERT_EQUAL(548, f.canvas.ops[1].x);
  TEST_ASSERT_TRUE(f.canvas.ops[2].kind == Op::Text);
  TEST_ASSERT_EQUAL(2, s.size());
}

void test_screen_capacity() {
  Screen s;
  RectWidget r(0, 0, 1, 1, Color::Black);
  for (int i = 0; i < Screen::kMaxWidgets; i++) TEST_ASSERT_TRUE(s.add(r));
  TEST_ASSERT_FALSE(s.add(r));
}

void test_full_dashboard_uses_red_only_for_headings_and_lines() {
  Fixture f;
  WeatherData w = sampleWeather();
  BitcoinData b;
  b.valid = true;
  b.usd = 98765;
  b.chf = 87654;
  b.change24h = 2.5f;
  QuoteData spx, gold;
  spx.valid = true;
  spx.close = 6745.1f;
  spx.changePct = 0.2f;
  spx.closeTime = kThu1430;
  fake::Network net;
  fake::Freshness fresh;
  fresh.newest = kNow;

  PollenData pollen = pollenWith(PollenType::Grass, 60.0f);
  TransitData transit = sampleTransit();

  ClockWidget clock(w, "Bern");
  OutdoorWidget outdoor(w, pollen);
  TransitWidget transitW(transit, "Zollikofen, ", 2);
  IndoorData indoorData = sampleIndoor();
  IndoorWidget indoorW(indoorData);
  RectWidget divider(layout::kDividerX, layout::kDividerY, layout::kDividerW, layout::kDividerH,
                     Color::Accent);
  BitcoinWidget btcW(b, 6);
  QuoteWidget spxW(spx, layout::marketBlockY(1), "S&P 500", "");
  QuoteWidget goldW(gold, layout::marketBlockY(2), "Gold (Unze)", "$ ");
  ForecastWidget forecast(w);
  StatusWidget status(net, fresh);
  Screen s;
  s.add(clock);
  s.add(outdoor);
  s.add(divider);
  s.add(btcW);
  s.add(spxW);
  s.add(goldW);
  s.add(transitW);
  s.add(indoorW);
  s.add(forecast);
  s.add(status);
  s.draw(f.canvas, f.ctx);

  const std::set<std::string> headings = {"Bitcoin",   "S&P 500",   "Gold (Unze)", "Heute",
                                          "Morgen",    "Mo 23.11.", "Di 24.11.",   "Mi 25.11.",
                                          "Sonne",     "UV",        "Pollen",      "34",
                                          "CO2",       "Temp.",     "Luftf."};
  for (const auto& op : f.canvas.ops) {
    if (op.color != Color::Accent) continue;
    if (op.kind == Op::Text) {
      TEST_ASSERT_TRUE_MESSAGE(headings.count(op.text) == 1, op.text.c_str());
    } else {
      TEST_ASSERT_TRUE(op.kind == Op::Rect || op.kind == Op::VLine);
    }
  }
  // alle Ueberschriften sind tatsaechlich rot
  for (const auto& h : headings) {
    const Op* op = f.canvas.findText(h);
    TEST_ASSERT_NOT_NULL_MESSAGE(op, h.c_str());
    TEST_ASSERT_TRUE(op->color == Color::Accent);
  }
  // Gold ohne Daten, Rest mit Daten
  TEST_ASSERT_NOT_NULL(f.canvas.findText("keine Daten"));
  TEST_ASSERT_NOT_NULL(f.canvas.findText("$ 98'765"));
  TEST_ASSERT_NOT_NULL(f.canvas.findText("6'745.10"));
  TEST_ASSERT_NOT_NULL(f.canvas.findText("Daten 18:45"));
  TEST_ASSERT_NOT_NULL(f.canvas.findText("Gräser stark"));
  TEST_ASSERT_NOT_NULL(f.canvas.findText("18:55 +2'"));
  // Trennlinien: senkrecht oben, waagrecht ueber der Prognose
  TEST_ASSERT_EQUAL(2, f.canvas.count(Op::Rect, Color::Accent));
}

// ====================================================================== Sonne / UV / Pollen

static PollenData pollenWith(PollenType type, float value) {
  PollenData p;
  p.valid = true;
  for (float& v : p.dailyMax) v = 0.0f;
  p.dailyMax[static_cast<int>(type)] = value;
  return p;
}

void test_outdoor_shows_today_sun_uv_and_no_pollen() {
  Fixture f;
  WeatherData w = sampleWeather();
  PollenData p = pollenWith(PollenType::Birch, 0.0f);
  OutdoorWidget(w, p).draw(f.canvas, f.ctx);
  assertText(f.canvas, "Sonne", 300, 164, Font::HelvB14, Align::Left, Color::Accent);
  assertText(f.canvas, "UV", 300, 190, Font::HelvB14, Align::Left, Color::Accent);
  assertText(f.canvas, "Pollen", 300, 216, Font::HelvB14, Align::Left, Color::Accent);
  assertText(f.canvas, "07:41 - 16:49", 384, 164, Font::HelvR14, Align::Left, Color::Black);
  assertText(f.canvas, "2 niedrig", 384, 190, Font::HelvR14, Align::Left, Color::Black);
  assertText(f.canvas, "keine", 384, 216, Font::HelvR14, Align::Left, Color::Black);
}

void test_outdoor_shows_strongest_pollen() {
  Fixture f;
  WeatherData w = sampleWeather();
  PollenData p = pollenWith(PollenType::Birch, 95.5f);
  OutdoorWidget(w, p).draw(f.canvas, f.ctx);
  assertText(f.canvas, "Birke stark", 384, 216, Font::HelvR14, Align::Left, Color::Black);
}

void test_outdoor_long_value_uses_smaller_font() {
  Fixture f;  // Fake: 10 px pro Byte -> 19 Bytes = 190 px > 154 px
  WeatherData w = sampleWeather();
  PollenData p = pollenWith(PollenType::Ragweed, 80.0f);
  OutdoorWidget(w, p).draw(f.canvas, f.ctx);
  assertText(f.canvas, "Ambrosia sehr stark", 384, 216, Font::HelvR12, Align::Left, Color::Black);
}

void test_outdoor_without_data_shows_placeholders() {
  Fixture f;
  WeatherData w;
  PollenData p;
  OutdoorWidget(w, p).draw(f.canvas, f.ctx);
  int dashes = 0;
  for (const Op* op : f.canvas.texts())
    if (op->text == "-") dashes++;
  TEST_ASSERT_EQUAL(3, dashes);
  TEST_ASSERT_FALSE(f.canvas.hasTextContaining("nan"));
}

void test_outdoor_ignores_stale_forecast_after_midnight() {
  // Prognose beginnt erst morgen -> keine Werte für heute
  Fixture f;
  WeatherData w = sampleWeather();
  strcpy(w.days[0].date, "2026-11-22");
  strcpy(w.days[1].date, "2026-11-23");
  PollenData p = pollenWith(PollenType::Grass, 0.0f);
  OutdoorWidget(w, p).draw(f.canvas, f.ctx);
  TEST_ASSERT_NULL(f.canvas.findText("07:41 - 16:49"));
  TEST_ASSERT_FALSE(f.canvas.hasTextContaining("niedrig"));
  TEST_ASSERT_NOT_NULL(f.canvas.findText("keine"));  // Pollen unabhängig vom Wetter
}

void test_outdoor_missing_uv_or_sun_of_today() {
  Fixture f;
  WeatherData w = sampleWeather();
  w.days[1].uvMax = NAN;
  w.days[1].sunset[0] = '\0';
  PollenData p;
  OutdoorWidget(w, p).draw(f.canvas, f.ctx);
  int dashes = 0;
  for (const Op* op : f.canvas.texts())
    if (op->text == "-") dashes++;
  TEST_ASSERT_EQUAL(3, dashes);
}

// ====================================================================== OeV

static TransitData sampleTransit() {
  TransitData t;
  t.valid = true;
  auto add = [&](const char* to, int minutesFromNow, int delay) {
    Departure& d = t.departures[t.count++];
    strcpy(d.category, "B");
    strcpy(d.line, "34");
    strcpy(d.destination, to);
    d.scheduled = kNow + minutesFromNow * 60;
    d.delayMin = delay;
  };
  add("Zollikofen, Hirzenfeld", -3, 0);       // abgefahren
  add("Unterzollikofen, Bahnhof", 1, 0);      // zu knapp (Fussweg 2 Min.)
  add("Unterzollikofen, Bahnhof", 10, 2);     // 18:55 +2'
  add("Zollikofen, Hirzenfeld", 14, 0);       // 18:59
  add("Unterzollikofen, Bahnhof", 25, 0);
  return t;
}

void test_transit_shows_next_two_reachable_departures() {
  Fixture f;
  f.canvas.charWidth = 6;  // naeher an echten Breiten (~7-8 px pro Zeichen)
  TransitData t = sampleTransit();
  TransitWidget(t, "Zollikofen, ", 2).draw(f.canvas, f.ctx);
  // Zeile 1: Platz fuer Ziel = 276 - 54 ("18:55 +2'") - 8 - 50 = 164 px;
  // "Unterzollikofen, Bahnhof" (144 px) passt ganz
  assertText(f.canvas, "Unterzollikofen, Bahnhof", 50, 198, Font::HelvR14, Align::Left,
             Color::Black);
  // Abfahrtszeit direkt hinter dem Ziel: 50 + 144 + 8
  assertText(f.canvas, "18:55 +2'", 202, 198, Font::HelvB14, Align::Left, Color::Black);
  // Zeile 2: Praefix entfernt, Zeit hinter "Hirzenfeld" (60 px)
  assertText(f.canvas, "Hirzenfeld", 50, 224, Font::HelvR14, Align::Left, Color::Black);
  assertText(f.canvas, "18:59", 118, 224, Font::HelvB14, Align::Left, Color::Black);
  // Liniennummer rot links in der Spalte, je Zeile einmal
  int lines = 0;
  for (const Op* op : f.canvas.texts())
    if (op->text == "34") {
      lines++;
      TEST_ASSERT_EQUAL(layout::kTransitX, op->x);
      TEST_ASSERT_TRUE(op->color == Color::Accent);
      TEST_ASSERT_TRUE(op->font == Font::HelvB14);
    }
  TEST_ASSERT_EQUAL(2, lines);
  TEST_ASSERT_EQUAL(6, (int)f.canvas.texts().size());
}

void test_transit_time_never_passes_divider() {
  // Fake-Breite 10 px pro Byte: lange Ziele werden gekuerzt, bis Ziel + Zeit passen
  Fixture f;
  TransitData t = sampleTransit();
  TransitWidget(t, "Zollikofen, ", 2).draw(f.canvas, f.ctx);
  for (const Op* op : f.canvas.texts()) {
    const int right = op->x + f.canvas.textWidth(op->text.c_str(), op->font);
    TEST_ASSERT_TRUE_MESSAGE(right <= layout::kTransitRight, op->text.c_str());
  }
  const Op* time = f.canvas.findText("18:55 +2'");
  TEST_ASSERT_NOT_NULL(time);
  // Ziel wurde gekuerzt (kleinere Schrift, ".."), Zeit direkt dahinter
  const Op* dest = nullptr;
  for (const Op* op : f.canvas.texts())
    if (op->x == layout::kTransitDestX && op->y == layout::kTransitFirstBaseline) dest = op;
  TEST_ASSERT_NOT_NULL(dest);
  TEST_ASSERT_TRUE(dest->font == Font::HelvR12);
  TEST_ASSERT_TRUE(dest->text.size() > 2 && dest->text.substr(dest->text.size() - 2) == "..");
  TEST_ASSERT_EQUAL(layout::kTransitDestX + (int)dest->text.size() * 10 + layout::kTransitGap,
                    time->x);
}

void test_transit_uses_render_time_not_wall_clock() {
  Fixture f;
  TransitData t = sampleTransit();
  f.ctx.now = kNow + 12 * 60;  // 18:57: 18:55+2' fährt gerade (zu knapp)
  TransitWidget(t, "Zollikofen, ", 2).draw(f.canvas, f.ctx);
  TEST_ASSERT_NULL(f.canvas.findText("18:55 +2'"));
  TEST_ASSERT_NOT_NULL(f.canvas.findText("18:59"));
  TEST_ASSERT_NOT_NULL(f.canvas.findText("19:10"));
}

void test_outdoor_uv_number_matches_category_rounding() {
  Fixture f;
  WeatherData w = sampleWeather();
  w.days[1].uvMax = 2.5f;  // printf("%.0f") ergaebe "2" (Ties-to-even), Kategorie rundet auf 3
  OutdoorWidget(w, pollenWith(PollenType::Birch, 0.0f)).draw(f.canvas, f.ctx);
  assertText(f.canvas, "3 mässig", 384, 190, Font::HelvR14, Align::Left, Color::Black);
}

void test_transit_truncation_removes_one_char_after_multibyte() {
  Fixture f;
  TransitData t;
  t.valid = true;
  Departure& d = t.departures[t.count++];
  strcpy(d.category, "S");
  strcpy(d.line, "7");
  strcpy(d.destination, "ABCDEFGHIJKL\xC3\xBC" "XYZ");  // 17 Bytes
  d.scheduled = kNow + 600;
  fake::Canvas narrow;
  narrow.charWidth = 10;  // max. 16 Bytes inkl. ".."
  TransitWidget(t, "", 0).draw(narrow, f.ctx);
  const Op* dest = nullptr;
  for (const Op* op : narrow.texts())
    if (op->x == layout::kTransitDestX) dest = op;
  TEST_ASSERT_NOT_NULL(dest);
  TEST_ASSERT_EQUAL_STRING("ABCDEFGHIJKL\xC3\xBC..", dest->text.c_str());
}

void test_transit_truncates_long_destination_utf8_safe() {
  Fixture f;
  TransitData t;
  t.valid = true;
  Departure& d = t.departures[t.count++];
  strcpy(d.category, "S");
  strcpy(d.line, "7");
  strcpy(d.destination, "ABCDEFGHIJKLM\xC3\xBCXYZ");  // 18 Bytes, kein Komma
  d.scheduled = kNow + 600;

  fake::Canvas wide;
  wide.charWidth = 6;  // Platz: 276 - 30 ("18:55") - 8 - 50 = 188 px; Text 108 px -> passt
  TransitWidget(t, "", 0).draw(wide, f.ctx);
  TEST_ASSERT_NOT_NULL(wide.findText("ABCDEFGHIJKLM\xC3\xBCXYZ"));
  TEST_ASSERT_NOT_NULL(wide.findText("S7"));

  fake::Canvas narrow;
  narrow.charWidth = 10;  // Platz: 276 - 50 - 8 - 50 = 168 px -> max. 16 Bytes inkl. ".."
  TransitWidget(t, "", 0).draw(narrow, f.ctx);
  const Op* dest = nullptr;
  for (const Op* op : narrow.texts())
    if (op->x == layout::kTransitDestX) dest = op;
  TEST_ASSERT_NOT_NULL(dest);
  TEST_ASSERT_TRUE(dest->font == Font::HelvR12);
  // Naives Abschneiden auf 14 Bytes + ".." passte auch, wuerde aber das "ü" halbieren
  TEST_ASSERT_EQUAL_STRING("ABCDEFGHIJKLM..", dest->text.c_str());
  // Zeit folgt direkt dem gekuerzten Ziel
  const Op* time = narrow.findText("18:55");
  TEST_ASSERT_NOT_NULL(time);
  TEST_ASSERT_EQUAL(layout::kTransitDestX + 15 * 10 + layout::kTransitGap, time->x);
}

void test_transit_without_data_or_departures() {
  Fixture f;
  TransitData t;
  TransitWidget(t, "", 2).draw(f.canvas, f.ctx);
  assertText(f.canvas, "ÖV: keine Daten", 14, 198, Font::HelvR14, Align::Left, Color::Black);

  fake::Canvas c2;
  TransitData empty;
  empty.valid = true;
  TransitWidget(empty, "", 2).draw(c2, f.ctx);
  TEST_ASSERT_NOT_NULL(c2.findText("Keine Abfahrten"));

  fake::Canvas c3;
  RenderContext noTime{f.local, false, f.clock, kNow};
  TransitData tr = sampleTransit();
  TransitWidget(tr, "", 2).draw(c3, noTime);
  TEST_ASSERT_TRUE(c3.ops.empty());  // dort steht der Warte-Hinweis der Uhr
}

// ====================================================================== Raumsensor

static IndoorData sampleIndoor() {
  IndoorData d;
  d.valid = true;
  d.co2 = 850;
  d.temperature = 21.34f;
  d.humidity = 44.6f;
  d.measuredAt = kNow - 60;
  return d;
}

void test_indoor_shows_labelled_co2_temperature_and_humidity() {
  Fixture f;
  f.canvas.charWidth = 8;
  IndoorData d = sampleIndoor();
  IndoorWidget(d).draw(f.canvas, f.ctx);
  assertText(f.canvas, "CO2", 300, 30, Font::HelvB14, Align::Left, Color::Accent);
  assertText(f.canvas, "850", 300, 80, Font::Logisoso42Digits, Align::Left, Color::Black);
  // "ppm" und Bewertung direkt neben den Ziffern: 300 + 3 * 8 + 8
  assertText(f.canvas, "ppm", 332, 56, Font::HelvR14, Align::Left, Color::Black);
  assertText(f.canvas, "gut", 332, 80, Font::HelvB14, Align::Left, Color::Black);
  assertText(f.canvas, "Temp.", 300, 108, Font::HelvB14, Align::Left, Color::Accent);
  assertText(f.canvas, "21.3 °C", 384, 108, Font::HelvB18, Align::Left, Color::Black);
  assertText(f.canvas, "Luftf.", 300, 134, Font::HelvB14, Align::Left, Color::Accent);
  assertText(f.canvas, "45 %", 384, 134, Font::HelvB18, Align::Left, Color::Black);
  TEST_ASSERT_EQUAL(8, (int)f.canvas.texts().size());
}

void test_indoor_four_digit_co2_moves_unit_right() {
  Fixture f;
  f.canvas.charWidth = 25;  // ~Logisoso 42 px
  IndoorData d = sampleIndoor();
  d.co2 = 1450;
  IndoorWidget(d).draw(f.canvas, f.ctx);
  const Op* unit = f.canvas.findText("ppm");
  TEST_ASSERT_NOT_NULL(unit);
  TEST_ASSERT_EQUAL(300 + 4 * 25 + 8, unit->x);
}

void test_indoor_high_co2_says_ventilate() {
  Fixture f;
  IndoorData d = sampleIndoor();
  d.co2 = 1450;
  IndoorWidget(d).draw(f.canvas, f.ctx);
  TEST_ASSERT_NOT_NULL(f.canvas.findText("1450"));
  TEST_ASSERT_NOT_NULL(f.canvas.findText("lüften"));
}

void test_indoor_without_or_with_stale_data_shows_placeholder() {
  Fixture f;
  IndoorData none;
  IndoorWidget(none).draw(f.canvas, f.ctx);
  assertText(f.canvas, "CO2", 300, 30, Font::HelvB14, Align::Left, Color::Accent);
  assertText(f.canvas, "Temp.", 300, 108, Font::HelvB14, Align::Left, Color::Accent);
  assertText(f.canvas, "Luftf.", 300, 134, Font::HelvB14, Align::Left, Color::Accent);
  int dashes = 0;
  for (const Op* op : f.canvas.texts())
    if (op->text == "-") dashes++;
  TEST_ASSERT_EQUAL(3, dashes);  // CO2, Temperatur, Feuchte
  TEST_ASSERT_EQUAL(6, (int)f.canvas.texts().size());

  fake::Canvas stale;
  IndoorData old = sampleIndoor();
  old.measuredAt = kNow - IndoorWidget::kMaxAgeSec - 1;  // aelter als 10 Minuten
  IndoorWidget(old).draw(stale, f.ctx);
  TEST_ASSERT_NOT_NULL(stale.findText("-"));
  TEST_ASSERT_FALSE(stale.hasTextContaining("°C"));
  TEST_ASSERT_FALSE(stale.hasTextContaining("ppm"));

  fake::Canvas justFresh;
  old.measuredAt = kNow - IndoorWidget::kMaxAgeSec;
  IndoorWidget(old).draw(justFresh, f.ctx);
  TEST_ASSERT_TRUE(justFresh.hasTextContaining("ppm"));

  fake::Canvas future;  // Uhr wurde zurueckgestellt (z.B. NTP) -> nicht als frisch werten
  old.measuredAt = kNow + 5;
  IndoorWidget(old).draw(future, f.ctx);
  TEST_ASSERT_FALSE(future.hasTextContaining("ppm"));
}

void test_indoor_missing_humidity_shows_dash_not_nan() {
  Fixture f;
  IndoorData d = sampleIndoor();
  d.humidity = NAN;
  IndoorWidget(d).draw(f.canvas, f.ctx);
  TEST_ASSERT_NOT_NULL(f.canvas.findText("21.3 °C"));
  TEST_ASSERT_NOT_NULL(f.canvas.findText("- %"));
  TEST_ASSERT_FALSE(f.canvas.hasTextContaining("nan"));
}


int main() {
  UNITY_BEGIN();
  RUN_TEST(test_clock_without_valid_time_shows_placeholder);
  RUN_TEST(test_clock_shows_time_date_and_current_weather);
  RUN_TEST(test_clock_pads_hours_and_minutes);
  RUN_TEST(test_clock_long_weather_line_drops_location_to_stay_in_left_column);
  RUN_TEST(test_clock_weather_line_fits_with_location_by_default);
  RUN_TEST(test_layout_left_and_middle_columns);
  RUN_TEST(test_bitcoin_without_data);
  RUN_TEST(test_bitcoin_with_data);
  RUN_TEST(test_bitcoin_without_24h_change);
  RUN_TEST(test_quote_without_data);
  RUN_TEST(test_quote_with_data_and_local_close_day);
  RUN_TEST(test_quote_close_day_uses_local_timezone);
  RUN_TEST(test_bitcoin_missing_chf_shows_placeholder);
  RUN_TEST(test_market_blocks_are_stacked_76px_apart);
  RUN_TEST(test_forecast_without_data_shows_loading_text);
  RUN_TEST(test_forecast_five_columns_starting_today);
  RUN_TEST(test_forecast_with_fewer_days_after_start);
  RUN_TEST(test_forecast_missing_temperatures_show_placeholder);
  RUN_TEST(test_clock_missing_current_temperature_shows_placeholder);
  RUN_TEST(test_status_disconnected);
  RUN_TEST(test_status_without_any_data_draws_nothing);
  RUN_TEST(test_status_shows_local_time_of_newest_data);
  RUN_TEST(test_icons_are_black_and_white_only);
  RUN_TEST(test_icon_sun_and_cloud_shapes);
  RUN_TEST(test_icon_precipitation_variants);
  RUN_TEST(test_icon_geometry_matches_original_truncation);
  RUN_TEST(test_screen_clears_white_then_draws_widgets_in_order);
  RUN_TEST(test_screen_capacity);
  RUN_TEST(test_full_dashboard_uses_red_only_for_headings_and_lines);
  RUN_TEST(test_outdoor_shows_today_sun_uv_and_no_pollen);
  RUN_TEST(test_outdoor_shows_strongest_pollen);
  RUN_TEST(test_outdoor_long_value_uses_smaller_font);
  RUN_TEST(test_outdoor_without_data_shows_placeholders);
  RUN_TEST(test_outdoor_ignores_stale_forecast_after_midnight);
  RUN_TEST(test_outdoor_missing_uv_or_sun_of_today);
  RUN_TEST(test_transit_shows_next_two_reachable_departures);
  RUN_TEST(test_transit_time_never_passes_divider);
  RUN_TEST(test_transit_uses_render_time_not_wall_clock);
  RUN_TEST(test_transit_truncates_long_destination_utf8_safe);
  RUN_TEST(test_transit_truncation_removes_one_char_after_multibyte);
  RUN_TEST(test_outdoor_uv_number_matches_category_rounding);
  RUN_TEST(test_transit_without_data_or_departures);
  RUN_TEST(test_indoor_shows_labelled_co2_temperature_and_humidity);
  RUN_TEST(test_indoor_four_digit_co2_moves_unit_right);
  RUN_TEST(test_indoor_high_co2_says_ventilate);
  RUN_TEST(test_indoor_without_or_with_stale_data_shows_placeholder);
  RUN_TEST(test_indoor_missing_humidity_shows_dash_not_nan);
  return UNITY_END();
}
