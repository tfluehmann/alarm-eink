#pragma once
#include "ui/IDisplay.h"

// HINK-E075A07-A0 am Waveshare ESP32 Driver Board (GxEPD2 + U8g2).
class EpaperPanel : public dash::IDisplay {
 public:
  void begin();
  // 3-Farben-Displays koennen keinen schnellen Teil-Refresh -> immer voller Refresh (~15-20 s)
  void show(const dash::Screen& screen, const dash::RenderContext& ctx) override;
};
