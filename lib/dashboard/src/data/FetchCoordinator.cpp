#include "data/FetchCoordinator.h"

namespace dash {

FetchCoordinator::FetchCoordinator(INetwork& network, const IClock& clock, ILogger& log)
    : network_(network), clock_(clock), log_(log) {}

bool FetchCoordinator::add(IDataProvider& provider) {
  if (count_ >= kMaxSources) return false;
  entries_[count_++].provider = &provider;
  return true;
}

bool FetchCoordinator::isDue(const Entry& e, time_t now, bool force) const {
  const int interval = e.provider->intervalMinutes();
  return force ? isIntervalElapsed(e.state, interval, now) : isFetchDue(e.state, interval, now);
}

void FetchCoordinator::update(bool force) {
  const time_t now = clock_.now();

  bool anyDue = false;
  for (int i = 0; i < count_ && !anyDue; i++) anyDue = isDue(entries_[i], now, force);
  if (!anyDue) return;
  if (!network_.ensureConnected()) return;

  const bool timeValid = isPlausibleTime(now);
  for (int i = 0; i < count_; i++) {
    Entry& e = entries_[i];
    if (!isDue(e, now, force)) continue;
    // lastTry/lastOk werden mit dem Zeitpunkt des Durchlaufs gestempelt; fetch() bekommt
    // dagegen die aktuelle Zeit, weil vorherige Abrufe/Verbindungsaufbau dauern koennen
    // (wichtig fuer die Yahoo-Auswahl "laufender Handelstag").
    e.state.lastTry = now;
    if (e.provider->fetch(clock_.now())) {
      if (timeValid) e.state.lastOk = now;
    } else {
      log_.logf("Abruf %s fehlgeschlagen\n", e.provider->name());
    }
    if (!force) break;
  }
}

time_t FetchCoordinator::newestSuccess() const {
  time_t newest = 0;
  for (int i = 0; i < count_; i++)
    if (entries_[i].state.lastOk > newest) newest = entries_[i].state.lastOk;
  return newest;
}

}  // namespace dash
