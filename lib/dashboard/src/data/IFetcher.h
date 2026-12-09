#pragma once

namespace dash {

// Periodisch aktualisierbare Datenquelle (FetchCoordinator, Scd41Sensor, FetcherGroup).
class IFetcher {
 public:
  virtual ~IFetcher() = default;
  // force: Ratenbegrenzung ignorieren, alle faelligen Quellen sofort und in einem Durchlauf
  // aktualisieren, auch wenn der letzte Versuch kurz her ist (z.B. beim Start).
  virtual void update(bool force) = 0;
};

}  // namespace dash
