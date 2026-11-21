#pragma once
// Ganzer Bildschirm = weisser Hintergrund + Widgets in Registrier-Reihenfolge.

#include "ui/Widget.h"

namespace dash {

class Screen {
 public:
  static constexpr int kMaxWidgets = 12;

  bool add(const IWidget& widget);
  void draw(ICanvas& canvas, const RenderContext& ctx) const;
  int size() const { return count_; }

 private:
  const IWidget* widgets_[kMaxWidgets] = {};
  int count_ = 0;
};

}  // namespace dash
