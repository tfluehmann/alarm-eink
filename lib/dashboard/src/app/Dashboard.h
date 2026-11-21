#pragma once
// Ablaufsteuerung des Dashboards: wann gezeichnet und wann Daten geholt werden.
// main.cpp ruft nur start() in setup() und tick() in loop() auf.

#include "core/IClock.h"
#include "core/ISleeper.h"
#include "core/Scheduling.h"
#include "data/IFetcher.h"
#include "data/INetwork.h"
#include "ui/IDisplay.h"
#include "ui/Screen.h"

namespace dash {

class Dashboard {
 public:
  // Beim Start hoechstens so lange auf die NTP-Zeit warten.
  static constexpr int kTimeWaitSteps = 40;
  static constexpr unsigned long kTimeWaitStepMs = 250;

  Dashboard(const IClock& clock, INetwork& network, IFetcher& fetcher, IDisplay& display,
            const Screen& screen, ISleeper& sleeper, int displayIntervalMin);

  // WLAN verbinden, bis zu 10 s auf die NTP-Zeit warten, dann alle Quellen holen.
  void start();

  // Ein loop()-Durchlauf (ohne Pause):
  //  - neu zeichnen beim ersten Mal, sobald die Zeit erstmals gueltig ist, und dann alle
  //    displayIntervalMin Minuten zur vollen Marke;
  //  - Daten nur in der Mitte der Minute (Sekunde 20..49) holen.
  void tick();

 private:
  const IClock& clock_;
  INetwork& network_;
  IFetcher& fetcher_;
  IDisplay& display_;
  const Screen& screen_;
  ISleeper& sleeper_;
  RedrawPolicy redraw_;
};

}  // namespace dash
