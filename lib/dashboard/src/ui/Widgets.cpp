#include "ui/Widgets.h"

#include <cmath>
#include <cstdio>
#include <string>

#include "core/CivilDate.h"
#include "core/Forecast.h"
#include "core/Format.h"
#include "core/GermanText.h"
#include "core/WeatherCode.h"
#include "ui/Layout.h"
#include "ui/WeatherIcons.h"

namespace dash {

using namespace layout;

namespace {
const char* const kNoData = "keine Daten";

void heading(ICanvas& c, int y0, const char* title) {
  c.drawText(kMarketX, y0 + 20, title, Font::HelvB14, Align::Left, Color::Accent);
}
void mainValue(ICanvas& c, int y0, const std::string& value) {
  c.drawText(kMarketX, y0 + 50, value.c_str(), Font::HelvB24, Align::Left, Color::Black);
}
void noData(ICanvas& c, int y0) {
  c.drawText(kMarketX, y0 + 50, kNoData, Font::HelvR18, Align::Left, Color::Black);
}
void subLine(ICanvas& c, int y0, const std::string& text) {
  c.drawText(kMarketX, y0 + 72, text.c_str(), Font::HelvR14, Align::Left, Color::Black);
}

// Temperatur ohne Einheit ("%.0f" bzw. "%.1f"), fehlender Wert -> "-"
const char* temperature(char* buf, size_t len, float value, int decimals) {
  if (std::isnan(value)) return kMissingValue;
  snprintf(buf, len, "%.*f", decimals, value);
  return buf;
}
}  // namespace

// ---------------------------------------------------------------- Rechteck
void RectWidget::draw(ICanvas& canvas, const RenderContext&) const {
  canvas.fillRect(x_, y_, w_, h_, color_);
}

// ---------------------------------------------------------------- Uhr
void ClockWidget::draw(ICanvas& c, const RenderContext& ctx) const {
  if (!ctx.timeValid) {
    c.drawText(kClockX, kClockBaseline, "--:--", Font::Logisoso92Digits, Align::Left, Color::Black);
    c.drawText(kDateX, kDateBaseline, "Warte auf Zeit / WLAN ...", Font::HelvB24, Align::Left,
               Color::Black);
    return;
  }
  char buf[64];
  snprintf(buf, sizeof buf, "%02d:%02d", ctx.local.tm_hour, ctx.local.tm_min);
  c.drawText(kClockX, kClockBaseline, buf, Font::Logisoso92Digits, Align::Left, Color::Black);

  const std::string date = longDate(ctx.local);
  const Font dateFont =
      c.textWidth(date.c_str(), Font::HelvB24) <= kDateMaxWidth ? Font::HelvB24 : Font::HelvB18;
  c.drawText(kDateX, kDateBaseline, date.c_str(), dateFont, Align::Left, Color::Black);

  if (weather_.valid) {
    char temp[16];
    snprintf(buf, sizeof buf, "%s  ·  %s °C  ·  %s", location_,
             temperature(temp, sizeof temp, weather_.currentTemp, 1),
             weatherText(weather_.currentCode));
    c.drawText(kDateX, kCurrentWeatherBaseline, buf, Font::HelvR18, Align::Left, Color::Black);
  }
}

// ---------------------------------------------------------------- Bitcoin
void BitcoinWidget::draw(ICanvas& c, const RenderContext&) const {
  heading(c, y0_, "Bitcoin");
  if (!data_.valid) {
    noData(c, y0_);
    return;
  }
  mainValue(c, y0_, "$ " + formatNumber(data_.usd, 0));
  std::string sub = "CHF " + formatNumber(data_.chf, 0);
  if (!std::isnan(data_.change24h)) sub += "   " + formatPercent(data_.change24h) + " (24h)";
  subLine(c, y0_, sub);
}

// ---------------------------------------------------------------- Kurs
void QuoteWidget::draw(ICanvas& c, const RenderContext& ctx) const {
  heading(c, y0_, title_);
  if (!data_.valid) {
    noData(c, y0_);
    return;
  }
  mainValue(c, y0_, std::string(prefix_) + formatNumber(data_.close, 2));
  const struct tm ct = ctx.clock.toLocal(data_.closeTime);
  subLine(c, y0_,
          formatPercent(data_.changePct) + "   Schluss " +
              shortDayDate(ct.tm_wday, ct.tm_mday, ct.tm_mon + 1));
}

// ---------------------------------------------------------------- Prognose
void ForecastWidget::draw(ICanvas& c, const RenderContext& ctx) const {
  const int top = kForecastTop, colW = kForecastColumnWidth;
  c.fillRect(12, top, 856, 3, Color::Accent);
  if (!weather_.valid) {
    c.drawText(kWidth / 2, 390, "Wetterdaten werden geladen ...", Font::HelvR18, Align::Center,
               Color::Black);
    return;
  }

  const CivilDate today = civilFromTm(ctx.local);
  const int start = findForecastStart(weather_.days, kForecastDays, today);

  char buf[48];
  for (int col = 0; col < kForecastColumns && start + col < kForecastDays; col++) {
    const DayForecast& d = weather_.days[start + col];
    const int cx = col * colW + colW / 2;
    if (col > 0) c.drawFastVLine(col * colW, top + 18, 250, Color::Accent);

    c.drawText(cx, top + 40, forecastDayLabel(d.date, today).c_str(), Font::HelvB18,
               Align::Center, Color::Accent);
    drawWeatherIcon(c, cx, top + 110, 100, d.code);
    c.drawText(cx, top + 188, weatherText(d.code), Font::HelvR12, Align::Center, Color::Black);

    char tmax[16], tmin[16];
    snprintf(buf, sizeof buf, "%s° / %s°", temperature(tmax, sizeof tmax, d.tmax, 0),
             temperature(tmin, sizeof tmin, d.tmin, 0));
    c.drawText(cx, top + 224, buf, Font::HelvB18, Align::Center, Color::Black);
    if (d.rain >= 0) {
      snprintf(buf, sizeof buf, "Regen %d %%", d.rain);
      c.drawText(cx, top + 252, buf, Font::HelvR12, Align::Center, Color::Black);
    }
  }
}

// ---------------------------------------------------------------- Status
void StatusWidget::draw(ICanvas& c, const RenderContext& ctx) const {
  char buf[48];
  if (!network_.isConnected()) {
    snprintf(buf, sizeof buf, "WLAN getrennt");
  } else {
    const time_t newest = freshness_.newestSuccess();
    if (newest == 0) return;
    const struct tm lt = ctx.clock.toLocal(newest);
    snprintf(buf, sizeof buf, "Daten %02d:%02d", lt.tm_hour, lt.tm_min);
  }
  c.drawText(kStatusX, kStatusBaseline, buf, Font::HelvR08, Align::Right, Color::Black);
}

}  // namespace dash
