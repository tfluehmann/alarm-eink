#pragma once
// Zeichenflaeche. Geraet: GxEPD2 + U8g2; Tests: aufzeichnende Fake-Flaeche.

#include <cstdint>

namespace dash {

enum class Color : uint8_t { Black, White, Accent };  // Accent = Rot

// Verwendete U8g2-Schriften (Namen wie u8g2_font_<name>_tf / _tn)
enum class Font : uint8_t {
  Logisoso92Digits,  // grosse Uhrzeit
  Logisoso42Digits,  // CO2-Wert
  HelvB24,
  HelvB18,
  HelvR18,
  HelvB14,
  HelvR14,
  HelvR12,
  HelvR08,
};

enum class Align : uint8_t { Left, Center, Right };

class ICanvas {
 public:
  virtual ~ICanvas() = default;
  virtual void fillScreen(Color c) = 0;
  virtual void drawLine(int x0, int y0, int x1, int y1, Color c) = 0;
  virtual void drawFastVLine(int x, int y, int h, Color c) = 0;
  virtual void fillRect(int x, int y, int w, int h, Color c) = 0;
  virtual void fillCircle(int cx, int cy, int r, Color c) = 0;
  virtual void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, Color c) = 0;
  // y = Grundlinie, Text in UTF-8
  virtual void drawText(int x, int y, const char* text, Font font, Align align, Color c) = 0;
  virtual int textWidth(const char* text, Font font) = 0;
};

}  // namespace dash
