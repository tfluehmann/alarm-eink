#pragma once
// Ruft registrierte Datenquellen ab, sobald sie faellig sind.

#include "core/IClock.h"
#include "core/Scheduling.h"
#include "core/StatusSources.h"
#include "data/IDataProvider.h"
#include "data/IFetcher.h"
#include "data/ILogger.h"
#include "data/INetwork.h"

namespace dash {

class FetchCoordinator : public IFetcher, public IDataFreshness {
 public:
  static constexpr int kMaxSources = 8;

  FetchCoordinator(INetwork& network, const IClock& clock, ILogger& log);

  // Registriert eine Quelle (Abruf-Reihenfolge = Registrier-Reihenfolge).
  bool add(IDataProvider& provider);

  // Normal (force=false): holt hoechstens EINE faellige Quelle pro Aufruf, damit ein
  // Aufruf nicht mehrere TLS-Abrufe am Stueck blockiert; die naechste faellige Quelle
  // folgt beim naechsten Aufruf (Reihenfolge bleibt erhalten).
  // force=true: alle Quellen, deren Intervall abgelaufen ist, in einem Durchlauf und
  // ohne die Wartezeit "1 Versuch pro Minute" (beim Start).
  // Das WLAN wird nur aufgebaut, wenn wirklich eine Quelle faellig ist.
  // Solange die Uhr nicht gestellt ist, wird kein Erfolg vermerkt: Die Daten werden
  // angezeigt, aber nach der NTP-Synchronisation sofort neu geholt.
  void update(bool force = false) override;

  time_t newestSuccess() const override;
  int size() const { return count_; }
  const FetchState& state(int index) const { return entries_[index].state; }

 private:
  struct Entry {
    IDataProvider* provider = nullptr;
    FetchState state;
  };

  bool isDue(const Entry& e, time_t now, bool force) const;

  INetwork& network_;
  const IClock& clock_;
  ILogger& log_;
  Entry entries_[kMaxSources];
  int count_ = 0;
};

}  // namespace dash
