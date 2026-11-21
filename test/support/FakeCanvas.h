#pragma once
// Zeichenflaeche, die alle Aufrufe aufzeichnet (fuer Layout-Tests).

#include <cstring>
#include <string>
#include <vector>

#include "ui/ICanvas.h"

namespace fake {

struct Op {
  enum Kind { FillScreen, Line, VLine, Rect, Circle, Triangle, Text } kind;
  int x = 0, y = 0, a = 0, b = 0;  // Bedeutung je nach Art (z.B. w/h, x1/y1, r)
  dash::Color color = dash::Color::Black;
  dash::Font font = dash::Font::HelvR08;
  dash::Align align = dash::Align::Left;
  std::string text;
};

class Canvas : public dash::ICanvas {
 public:
  // Textbreite = Anzahl Bytes * charWidth (einfaches, vorhersagbares Modell)
  int charWidth = 10;

  void fillScreen(dash::Color c) override { add(Op::FillScreen, 0, 0, 0, 0, c); }
  void drawLine(int x0, int y0, int x1, int y1, dash::Color c) override {
    add(Op::Line, x0, y0, x1, y1, c);
  }
  void drawFastVLine(int x, int y, int h, dash::Color c) override { add(Op::VLine, x, y, 0, h, c); }
  void fillRect(int x, int y, int w, int h, dash::Color c) override { add(Op::Rect, x, y, w, h, c); }
  void fillCircle(int cx, int cy, int r, dash::Color c) override {
    add(Op::Circle, cx, cy, r, 0, c);
  }
  void fillTriangle(int x0, int y0, int, int, int, int, dash::Color c) override {
    add(Op::Triangle, x0, y0, 0, 0, c);
  }
  void drawText(int x, int y, const char* text, dash::Font font, dash::Align align,
                dash::Color c) override {
    Op op;
    op.kind = Op::Text;
    op.x = x;
    op.y = y;
    op.color = c;
    op.font = font;
    op.align = align;
    op.text = text;
    ops.push_back(op);
  }
  int textWidth(const char* text, dash::Font) override {
    widthQueries++;
    return static_cast<int>(strlen(text)) * charWidth;
  }

  // ---- Auswertung ----
  const Op* findText(const std::string& text) const {
    for (const auto& op : ops)
      if (op.kind == Op::Text && op.text == text) return &op;
    return nullptr;
  }
  bool hasTextContaining(const std::string& part) const {
    for (const auto& op : ops)
      if (op.kind == Op::Text && op.text.find(part) != std::string::npos) return true;
    return false;
  }
  std::vector<const Op*> texts() const {
    std::vector<const Op*> out;
    for (const auto& op : ops)
      if (op.kind == Op::Text) out.push_back(&op);
    return out;
  }
  int count(Op::Kind kind) const {
    int n = 0;
    for (const auto& op : ops)
      if (op.kind == kind) n++;
    return n;
  }
  int count(Op::Kind kind, dash::Color c) const {
    int n = 0;
    for (const auto& op : ops)
      if (op.kind == kind && op.color == c) n++;
    return n;
  }
  void clear() { ops.clear(); }

  std::vector<Op> ops;
  int widthQueries = 0;

 private:
  void add(Op::Kind k, int x, int y, int a, int b, dash::Color c) {
    Op op;
    op.kind = k;
    op.x = x;
    op.y = y;
    op.a = a;
    op.b = b;
    op.color = c;
    ops.push_back(op);
  }
};

}  // namespace fake
