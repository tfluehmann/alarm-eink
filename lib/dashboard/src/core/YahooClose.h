#pragma once
// Auswahl des Schlusskurses des letzten *abgeschlossenen* Handelstags.

#include <cmath>
#include <ctime>

namespace dash {

struct DailyClose {
  long timestamp;  // Beginn des Tagesbalkens (Unix-Zeit)
  float close;
};

struct TradingPeriod {
  long start = 0;  // Beginn der regulaeren Handelszeit heute (Unix-Zeit)
  long end = 0;
};

struct CloseSelection {
  bool ok = false;
  float close = NAN;
  float changePct = NAN;  // gegenueber dem vorherigen Schlusskurs
  time_t closeTime = 0;
};

// bars: nur Balken mit gueltigem Schlusskurs, chronologisch. Laeuft der Handel
// gerade (now in [start, end)) und gehoert der letzte Balken zu heute, ist er
// noch nicht abgeschlossen und der Vortag wird genommen. ok=false bei zu wenigen
// Balken oder ungueltigen Kursen (nicht endlich, Vortageskurs <= 0).
CloseSelection selectLastCompletedClose(const DailyClose* bars, int count,
                                        const TradingPeriod& regular, time_t now);

}  // namespace dash
