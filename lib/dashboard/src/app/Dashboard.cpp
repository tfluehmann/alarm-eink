#include "app/Dashboard.h"

namespace dash {

Dashboard::Dashboard(const IClock& clock, INetwork& network, IFetcher& fetcher,
                     IDisplay& display, const Screen& screen, ISleeper& sleeper,
                     int displayIntervalMin)
    : clock_(clock), network_(network), fetcher_(fetcher), display_(display), screen_(screen),
      sleeper_(sleeper), redraw_(displayIntervalMin) {}

void Dashboard::start() {
  if (!network_.ensureConnected()) return;
  for (int i = 0; i < kTimeWaitSteps && !clock_.isTimeValid(); i++)
    sleeper_.sleepMs(kTimeWaitStepMs);
  fetcher_.update(true);
}

void Dashboard::tick() {
  const time_t now = clock_.now();
  const struct tm local = clock_.toLocal(now);
  // Einmal pro Durchlauf bestimmt: Mit genau diesem Wert wird gezeichnet UND vermerkt.
  // (Ein erneutes Abfragen nach dem ~15-20 s langen Refresh koennte eine waehrenddessen
  // erfolgte NTP-Synchronisation als "mit gueltiger Zeit gezeichnet" verbuchen.)
  const bool timeValid = isPlausibleTime(now);

  if (redraw_.shouldRedraw(local.tm_min, timeValid)) {
    const RenderContext ctx{local, timeValid, clock_, now};
    display_.show(screen_, ctx);
    redraw_.markDrawn(local.tm_min, timeValid);
  }

  // Abruf-Fenster mit der aktuellen Zeit pruefen (ein Refresh kann gerade gedauert haben).
  const struct tm current = clock_.toLocal(clock_.now());
  if (isInFetchWindow(current.tm_sec)) fetcher_.update(false);
}

}  // namespace dash
