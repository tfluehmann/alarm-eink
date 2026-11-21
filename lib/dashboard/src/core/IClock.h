#pragma once
#include <ctime>

#include "core/TimeValidity.h"

namespace dash {

// Zeitquelle (Geraet: NTP-Systemzeit + Zeitzone; Tests: feste Zeit).
class IClock {
 public:
  virtual ~IClock() = default;
  virtual time_t now() const = 0;
  virtual struct tm toLocal(time_t t) const = 0;
  bool isTimeValid() const { return isPlausibleTime(now()); }
};

}  // namespace dash
