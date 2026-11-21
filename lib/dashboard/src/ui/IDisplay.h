#pragma once
#include "ui/Screen.h"

namespace dash {

// Physische Anzeige, die einen ganzen Bildschirm darstellt (Geraet: E-Paper; Tests: Fake).
class IDisplay {
 public:
  virtual ~IDisplay() = default;
  virtual void show(const Screen& screen, const RenderContext& ctx) = 0;
};

}  // namespace dash
