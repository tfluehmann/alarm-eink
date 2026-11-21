#pragma once
#include <Adafruit_GFX.h>
#include <U8g2_for_Adafruit_GFX.h>

#include "ui/ICanvas.h"

// ICanvas-Adapter: Grafik ueber Adafruit_GFX (GxEPD2), Text ueber U8g2-Fonts.
class GxEpdCanvas : public dash::ICanvas {
 public:
  GxEpdCanvas(Adafruit_GFX& gfx, U8G2_FOR_ADAFRUIT_GFX& u8g2) : gfx_(gfx), u8g2_(u8g2) {}

  void fillScreen(dash::Color c) override;
  void drawLine(int x0, int y0, int x1, int y1, dash::Color c) override;
  void drawFastVLine(int x, int y, int h, dash::Color c) override;
  void fillRect(int x, int y, int w, int h, dash::Color c) override;
  void fillCircle(int cx, int cy, int r, dash::Color c) override;
  void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, dash::Color c) override;
  void drawText(int x, int y, const char* text, dash::Font font, dash::Align align,
                dash::Color c) override;
  int textWidth(const char* text, dash::Font font) override;

 private:
  Adafruit_GFX& gfx_;
  U8G2_FOR_ADAFRUIT_GFX& u8g2_;
};
