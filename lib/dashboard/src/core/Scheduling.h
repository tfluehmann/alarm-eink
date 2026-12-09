#pragma once
// Zeitplanung fuer Datenabrufe und Display-Updates.

#include <ctime>

#include "core/TimeValidity.h"

namespace dash {

// Abrufe nur in der Mitte der Minute (Sekunde 20..49), damit sie nicht mit dem
// Display-Update zur vollen Minute kollidieren.
bool isInFetchWindow(int second);

struct FetchState {
  time_t lastOk = 0;   // letzter erfolgreicher Abruf (0 = nie)
  time_t lastTry = 0;  // letzter Versuch (0 = nie)
};

// Faellig, wenn nie erfolgreich oder Intervall seit dem letzten Erfolg abgelaufen.
bool isIntervalElapsed(const FetchState& state, int intervalMin, time_t now);

// Wie isIntervalElapsed, aber hoechstens ein Versuch pro Minute.
bool isFetchDue(const FetchState& state, int intervalMin, time_t now);

// Neu zeichnen beim Start, sobald die Zeit erstmals gueltig ist, und dann alle
// intervalMin Minuten zur vollen Marke (z.B. :00, :05, :10).
class RedrawPolicy {
 public:
  // intervalMin wird auf 1..30 begrenzt: Bei >= 60 gaebe es nur die Minute :00, die dann nie
  // wieder als "neu" erkannt wuerde.
  explicit RedrawPolicy(int intervalMin)
      : intervalMin_(intervalMin < 1 ? 1 : (intervalMin > 30 ? 30 : intervalMin)) {}

  bool shouldRedraw(int minute, bool timeValid) const;
  void markDrawn(int minute, bool timeValid);

 private:
  int intervalMin_;
  int lastDrawnMinute_ = -1;
  bool drewWithValidTime_ = false;
};

}  // namespace dash
