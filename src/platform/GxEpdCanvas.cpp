#include "GxEpdCanvas.h"

#include <GxEPD2.h>

using dash::Align;
using dash::Color;
using dash::Font;

namespace {
uint16_t toEpd(Color c) {
  switch (c) {
    case Color::White: return GxEPD_WHITE;
    case Color::Accent: return GxEPD_RED;  // Trennlinien und Ueberschriften
    case Color::Black:
    default: return GxEPD_BLACK;
  }
}

const uint8_t* toU8g2(Font f) {
  switch (f) {
    case Font::Logisoso92Digits: return u8g2_font_logisoso92_tn;
    case Font::Logisoso42Digits: return u8g2_font_logisoso42_tn;
    case Font::HelvB24: return u8g2_font_helvB24_tf;
    case Font::HelvB18: return u8g2_font_helvB18_tf;
    case Font::HelvR18: return u8g2_font_helvR18_tf;
    case Font::HelvB14: return u8g2_font_helvB14_tf;
    case Font::HelvR14: return u8g2_font_helvR14_tf;
    case Font::HelvR12: return u8g2_font_helvR12_tf;
    case Font::HelvR08:
    default: return u8g2_font_helvR08_tf;
  }
}
}  // namespace

void GxEpdCanvas::fillScreen(Color c) { gfx_.fillScreen(toEpd(c)); }

void GxEpdCanvas::drawLine(int x0, int y0, int x1, int y1, Color c) {
  gfx_.drawLine(x0, y0, x1, y1, toEpd(c));
}

void GxEpdCanvas::drawFastVLine(int x, int y, int h, Color c) {
  gfx_.drawFastVLine(x, y, h, toEpd(c));
}

void GxEpdCanvas::fillRect(int x, int y, int w, int h, Color c) {
  gfx_.fillRect(x, y, w, h, toEpd(c));
}

void GxEpdCanvas::fillCircle(int cx, int cy, int r, Color c) {
  gfx_.fillCircle(cx, cy, r, toEpd(c));
}

void GxEpdCanvas::fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, Color c) {
  gfx_.fillTriangle(x0, y0, x1, y1, x2, y2, toEpd(c));
}

void GxEpdCanvas::drawText(int x, int y, const char* text, Font font, Align align, Color c) {
  u8g2_.setFont(toU8g2(font));
  u8g2_.setForegroundColor(toEpd(c));
  const int w = u8g2_.getUTF8Width(text);
  if (align == Align::Center) x -= w / 2;
  else if (align == Align::Right) x -= w;
  u8g2_.drawUTF8(x, y, text);
  u8g2_.setForegroundColor(GxEPD_BLACK);
}

int GxEpdCanvas::textWidth(const char* text, Font font) {
  u8g2_.setFont(toU8g2(font));
  return u8g2_.getUTF8Width(text);
}
