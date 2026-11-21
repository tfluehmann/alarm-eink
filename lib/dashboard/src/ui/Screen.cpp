#include "ui/Screen.h"

namespace dash {

bool Screen::add(const IWidget& widget) {
  if (count_ >= kMaxWidgets) return false;
  widgets_[count_++] = &widget;
  return true;
}

void Screen::draw(ICanvas& canvas, const RenderContext& ctx) const {
  canvas.fillScreen(Color::White);
  for (int i = 0; i < count_; i++) widgets_[i]->draw(canvas, ctx);
}

}  // namespace dash
