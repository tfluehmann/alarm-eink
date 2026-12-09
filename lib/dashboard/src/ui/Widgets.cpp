#include "ui/Widgets.h"

#include <cmath>
#include <cstdio>
#include <string>

#include "core/CivilDate.h"
#include "core/Exposure.h"
#include "core/Forecast.h"
#include "core/Format.h"
#include "core/GermanText.h"
#include "core/Transit.h"
#include "core/WeatherCode.h"
#include "ui/Layout.h"
#include "ui/WeatherIcons.h"

namespace dash {

using namespace layout;

namespace {
const char* const kNoData = "keine Daten";

void heading(ICanvas& c, int y0, const char* title) {
  c.drawText(kMarketX, y0 + 28, title, Font::HelvB14, Align::Left, Color::Accent);
}
void mainValue(ICanvas& c, int y0, const std::string& value) {
  c.drawText(kMarketRight, y0 + 28, value.c_str(), Font::HelvB24, Align::Right, Color::Black);
}
void noData(ICanvas& c, int y0) {
  c.drawText(kMarketRight, y0 + 28, kNoData, Font::HelvR18, Align::Right, Color::Black);
}
void subLine(ICanvas& c, int y0, const std::string& text) {
  c.drawText(kMarketX, y0 + 50, text.c_str(), Font::HelvR14, Align::Left, Color::Black);
}

// HelvR14, bei Platzmangel HelvR12
Font fittingFont(ICanvas& c, const char* text, int maxWidth) {
  return c.textWidth(text, Font::HelvR14) <= maxWidth ? Font::HelvR14 : Font::HelvR12;
}

// Kuerzt UTF-8-Text (HelvR12) mit ".." auf maxWidth, ohne Multibyte-Zeichen zu zerschneiden.
std::string truncateToWidth(ICanvas& c, std::string text, int maxWidth) {
  if (c.textWidth(text.c_str(), Font::HelvR12) <= maxWidth) return text;
  while (!text.empty()) {
    // Genau ein Zeichen entfernen: erst Folgebytes (10xxxxxx), dann das Start-/ASCII-Byte.
    while (!text.empty() && (static_cast<unsigned char>(text.back()) & 0xC0) == 0x80)
      text.pop_back();
    if (!text.empty()) text.pop_back();
    const std::string candidate = text + "..";
    if (c.textWidth(candidate.c_str(), Font::HelvR12) <= maxWidth) return candidate;
  }
  return "";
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
    c.drawText(kDateX, kDateBaseline, "Warte auf Zeit / WLAN ...", Font::HelvB18, Align::Left,
               Color::Black);
    return;
  }
  char buf[64];
  snprintf(buf, sizeof buf, "%02d:%02d", ctx.local.tm_hour, ctx.local.tm_min);
  c.drawText(kClockX, kClockBaseline, buf, Font::Logisoso92Digits, Align::Left, Color::Black);

  c.drawText(kDateX, kDateBaseline, compactDate(ctx.local).c_str(), Font::HelvB24, Align::Left,
             Color::Black);

  if (weather_.valid) {
    char temp[16];
    const char* tempText = temperature(temp, sizeof temp, weather_.currentTemp, 1);
    // Etwas kleiner als das Datum. Zu breit fuer den Platz links der Sensor-Spalte ->
    // HelvB14, notfalls ohne Ortsnamen.
    snprintf(buf, sizeof buf, "%s · %s °C · %s", location_, tempText,
             weatherText(weather_.currentCode));
    Font font = Font::HelvB18;
    if (c.textWidth(buf, font) > kCurrentWeatherMaxWidth) font = Font::HelvB14;
    if (c.textWidth(buf, font) > kCurrentWeatherMaxWidth)
      snprintf(buf, sizeof buf, "%s °C · %s", tempText, weatherText(weather_.currentCode));
    c.drawText(kDateX, kCurrentWeatherBaseline, buf, font, Align::Left, Color::Black);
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

// ---------------------------------------------------------------- Sonne / UV / Pollen
void OutdoorWidget::draw(ICanvas& c, const RenderContext& ctx) const {
  // Werte von heute aus der Prognose (nach Mitternacht nicht mehr den Vortag zeigen)
  const DayForecast* today = nullptr;
  if (weather_.valid && ctx.timeValid) {
    const CivilDate date = civilFromTm(ctx.local);
    const DayForecast& d = weather_.days[findForecastStart(weather_.days, kForecastDays, date)];
    CivilDate dayDate;
    if (parseIsoDate(d.date, dayDate) && dayDate == date) today = &d;
  }

  char sun[24], uv[24], pollen[40];
  if (today && today->sunrise[0] && today->sunset[0]) {
    snprintf(sun, sizeof sun, "%s - %s", today->sunrise, today->sunset);
  } else {
    snprintf(sun, sizeof sun, "%s", kMissingValue);
  }
  if (today && std::isfinite(today->uvMax)) {
    // Gleiche Rundung (half-up) fuer Zahl und Bewertung; printf rundet .5 zur geraden Zahl.
    const float uvRounded = std::round(today->uvMax);
    snprintf(uv, sizeof uv, "%.0f %s", uvRounded, uvCategory(uvRounded));
  } else {
    snprintf(uv, sizeof uv, "%s", kMissingValue);
  }
  if (pollen_.valid) {
    const PollenSummary top = strongestPollen(pollen_);
    if (top.level == PollenLevel::None) {
      snprintf(pollen, sizeof pollen, "%s", pollenLevelText(PollenLevel::None));
    } else {
      snprintf(pollen, sizeof pollen, "%s %s", pollenName(top.type), pollenLevelText(top.level));
    }
  } else {
    snprintf(pollen, sizeof pollen, "%s", kMissingValue);
  }

  const char* labels[] = {"Sonne", "UV", "Pollen"};
  const char* values[] = {sun, uv, pollen};
  for (int i = 0; i < 3; i++) {
    const int y = kOutdoorFirstBaseline + i * kOutdoorLineHeight;
    c.drawText(kOutdoorLabelX, y, labels[i], Font::HelvB14, Align::Left, Color::Accent);
    c.drawText(kOutdoorValueX, y, values[i], fittingFont(c, values[i], kOutdoorValueMaxWidth),
               Align::Left, Color::Black);
  }
}

// ---------------------------------------------------------------- OeV
void TransitWidget::draw(ICanvas& c, const RenderContext& ctx) const {
  const int y0 = kTransitFirstBaseline;
  if (!ctx.timeValid) return;  // dort steht der Warte-Hinweis der Uhr
  if (!data_.valid) {
    c.drawText(kTransitX, y0, "ÖV: keine Daten", Font::HelvR14, Align::Left, Color::Black);
    return;
  }
  int idx[kTransitRows];
  const int n = selectUpcoming(data_, ctx.now, leadMinutes_, kTransitRows, idx);
  if (n == 0) {
    c.drawText(kTransitX, y0, "Keine Abfahrten", Font::HelvR14, Align::Left, Color::Black);
    return;
  }
  for (int row = 0; row < n; row++) {
    const Departure& d = data_.departures[idx[row]];
    const int y = y0 + row * kTransitLineHeight;

    c.drawText(kTransitX, y, lineLabel(d).c_str(), Font::HelvB14, Align::Left, Color::Accent);

    const struct tm dep = ctx.clock.toLocal(d.scheduled);
    char when[24];
    if (d.delayMin > 0) {
      snprintf(when, sizeof when, "%02d:%02d +%d'", dep.tm_hour, dep.tm_min, d.delayMin);
    } else {
      snprintf(when, sizeof when, "%02d:%02d", dep.tm_hour, dep.tm_min);
    }

    // Ziel: Praefix weg; zu lang -> Teil vor dem Komma; immer noch zu lang -> kleiner + kuerzen
    const int maxWidth =
        kTransitRight - c.textWidth(when, Font::HelvB14) - kTransitGap - kTransitDestX;
    std::string dest = stripPrefix(d.destination, stripPrefix_);
    Font destFont = Font::HelvR14;
    if (c.textWidth(dest.c_str(), destFont) > maxWidth) dest = beforeComma(dest.c_str());
    if (c.textWidth(dest.c_str(), destFont) > maxWidth) {
      dest = truncateToWidth(c, dest, maxWidth);
      destFont = Font::HelvR12;
    }
    c.drawText(kTransitDestX, y, dest.c_str(), destFont, Align::Left, Color::Black);

    // Abfahrtszeit direkt hinter dem Ziel
    const int timeX = kTransitDestX + c.textWidth(dest.c_str(), destFont) + kTransitGap;
    c.drawText(timeX, y, when, Font::HelvB14, Align::Left, Color::Black);
  }
}

// ---------------------------------------------------------------- Raumsensor
void IndoorWidget::draw(ICanvas& c, const RenderContext& ctx) const {
  c.drawText(kMidX, kIndoorLabelBaseline, "CO2", Font::HelvB14, Align::Left, Color::Accent);
  c.drawText(kMidX, kIndoorTempBaseline, "Temp.", Font::HelvB14, Align::Left, Color::Accent);
  c.drawText(kMidX, kIndoorHumidityBaseline, "Luftf.", Font::HelvB14, Align::Left,
             Color::Accent);

  const bool fresh = data_.valid && ctx.now >= data_.measuredAt &&
                     ctx.now - data_.measuredAt <= kMaxAgeSec;
  if (!fresh) {
    c.drawText(kMidX, kIndoorCo2Baseline, kMissingValue, Font::HelvB24, Align::Left,
               Color::Black);
    c.drawText(kMidValueX, kIndoorTempBaseline, kMissingValue, Font::HelvB18, Align::Left,
               Color::Black);
    c.drawText(kMidValueX, kIndoorHumidityBaseline, kMissingValue, Font::HelvB18, Align::Left,
               Color::Black);
    return;
  }

  char buf[24];
  snprintf(buf, sizeof buf, "%u", static_cast<unsigned>(data_.co2));
  c.drawText(kMidX, kIndoorCo2Baseline, buf, Font::Logisoso42Digits, Align::Left, Color::Black);
  const int x = kMidX + c.textWidth(buf, Font::Logisoso42Digits) + kIndoorGap;
  c.drawText(x, kIndoorUnitBaseline, "ppm", Font::HelvR14, Align::Left, Color::Black);
  c.drawText(x, kIndoorCo2Baseline, co2Category(data_.co2), Font::HelvB14, Align::Left,
             Color::Black);

  // Zahl ohne Einheit, fehlender Wert -> "-" (gleiche Formatierung wie die Temperatur)
  char num[16];
  snprintf(buf, sizeof buf, "%s °C", temperature(num, sizeof num, data_.temperature, 1));
  c.drawText(kMidValueX, kIndoorTempBaseline, buf, Font::HelvB18, Align::Left, Color::Black);
  snprintf(buf, sizeof buf, "%s %%", temperature(num, sizeof num, data_.humidity, 0));
  c.drawText(kMidValueX, kIndoorHumidityBaseline, buf, Font::HelvB18, Align::Left,
             Color::Black);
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
