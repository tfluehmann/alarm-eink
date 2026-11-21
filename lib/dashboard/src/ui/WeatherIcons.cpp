#include "ui/WeatherIcons.h"

#include <cmath>

#include "core/WeatherCode.h"

namespace dash {

namespace {
constexpr double kPi = 3.1415926535897932384626433832795;

// Fliesskomma-Koordinate -> Pixel (abschneiden wie bei impliziter Umwandlung)
inline int px(double v) { return static_cast<int>(v); }

void cloudShape(ICanvas& c, int cx, int cy, int s, int in, Color color) {
  const int bottom = cy + s / 5;
  const int r1 = px(s * 0.20), r2 = px(s * 0.27), r3 = px(s * 0.19);
  c.fillCircle(px(cx - s * 0.28), bottom - r1, r1 - in, color);
  c.fillCircle(px(cx - s * 0.02), px(bottom - r2 - s * 0.06), r2 - in, color);
  c.fillCircle(px(cx + s * 0.29), bottom - r3, r3 - in, color);
  const int x0 = px(cx - s * 0.28), x1 = px(cx + s * 0.29);
  c.fillRect(x0, px(bottom - s * 0.2 + in), x1 - x0, px(s * 0.2 - 2 * in), color);
}

void drawPrecipitation(ICanvas& c, int cx, int cy, int s, WeatherIcon icon) {
  // Wolke oben, darunter Regen/Schnee/Blitz
  const int ccy = px(cy - s * 0.05);
  drawCloud(c, cx, ccy, px(s * 0.85));
  const int top = px(ccy + s * 0.85 * 0.2 + 8);
  if (icon == WeatherIcon::Thunder) {
    const int x = cx, y = top - 4;
    c.fillTriangle(x + 6, y, x - 12, px(y + s * 0.2), x + 2, px(y + s * 0.2), Color::Black);
    c.fillTriangle(x - 2, px(y + s * 0.16), x + 14, px(y + s * 0.16), x - 8, px(y + s * 0.38),
                   Color::Black);
  } else if (icon == WeatherIcon::Snow) {
    for (int i = 0; i < 3; i++) {
      const int x = px(cx + (i - 1) * s * 0.25), y = px(top + (i % 2) * s * 0.12 + 8);
      const int r = px(s * 0.06);
      drawThickLine(c, x - r, y, x + r, y, 2);
      drawThickLine(c, x - r / 2, y - r, x + r / 2, y + r, 2);
      drawThickLine(c, x - r / 2, y + r, x + r / 2, y - r, 2);
    }
  } else {
    const int drops = rainDropCount(icon);
    for (int i = 0; i < drops; i++) {
      const int x = px(cx + (i - (drops - 1) / 2.0f) * s * 0.18);
      drawThickLine(c, x + 4, top, x - 4, px(top + s * 0.18), 3);
    }
  }
}
}  // namespace

void drawThickLine(ICanvas& c, int x0, int y0, int x1, int y1, int w) {
  for (int dx = -w / 2; dx <= w / 2; dx++)
    for (int dy = -w / 2; dy <= w / 2; dy++)
      c.drawLine(x0 + dx, y0 + dy, x1 + dx, y1 + dy, Color::Black);
}

void drawSun(ICanvas& c, int cx, int cy, int r) {
  c.fillCircle(cx, cy, r, Color::Black);
  for (int i = 0; i < 8; i++) {
    // bewusst float (wie im Original), damit die Pixel identisch abgeschnitten werden
    const float a = static_cast<float>(i * kPi / 4);
    const int r0 = r + r / 2, r1 = r + r + r / 3;
    drawThickLine(c, px(cx + std::cos(a) * r0), px(cy + std::sin(a) * r0),
                  px(cx + std::cos(a) * r1), px(cy + std::sin(a) * r1), 3);
  }
}

void drawCloud(ICanvas& c, int cx, int cy, int s) {
  cloudShape(c, cx, cy, s, 0, Color::Black);
  cloudShape(c, cx, cy, s, 4, Color::White);
}

void drawWeatherIcon(ICanvas& c, int cx, int cy, int s, int code) {
  const WeatherIcon icon = weatherIcon(code);
  switch (icon) {
    case WeatherIcon::Clear:
      drawSun(c, cx, cy, px(s * 0.2));
      break;
    case WeatherIcon::PartlyCloudy:
      drawSun(c, px(cx + s * 0.15), px(cy - s * 0.12), px(s * 0.14));
      drawCloud(c, px(cx - s * 0.06), px(cy + s * 0.14), px(s * 0.75));
      break;
    case WeatherIcon::Overcast:
      drawCloud(c, cx, px(cy + s * 0.1), px(s * 0.95));
      break;
    case WeatherIcon::Fog:
      drawCloud(c, cx, px(cy - s * 0.02), px(s * 0.8));
      for (int i = 0; i < 3; i++) {
        const int y = px(cy + s * 0.25 + i * s * 0.09);
        drawThickLine(c, px(cx - s * 0.38 + (i % 2) * 8), y, px(cx + s * 0.38 - (i % 2) * 8), y,
                      3);
      }
      break;
    default:
      drawPrecipitation(c, cx, cy, s, icon);
      break;
  }
}

}  // namespace dash
