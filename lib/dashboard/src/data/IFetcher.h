#pragma once

namespace dash {

// Holt faellige Daten (implementiert vom FetchCoordinator).
class IFetcher {
 public:
  virtual ~IFetcher() = default;
  // force: alle faelligen Quellen sofort und in einem Durchlauf holen, auch wenn der
  // letzte Versuch weniger als eine Minute her ist (z.B. beim Start).
  virtual void update(bool force) = 0;
};

}  // namespace dash
