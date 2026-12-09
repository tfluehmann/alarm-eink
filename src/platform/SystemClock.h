#pragma once
#include <time.h>

#include "core/IClock.h"

// Systemzeit (per NTP gestellt, Zeitzone via configTzTime)
class SystemClock : public dash::IClock {
 public:
  time_t now() const override { return time(nullptr); }
  struct tm toLocal(time_t t) const override {
    struct tm lt{};
    localtime_r(&t, &lt);
    return lt;
  }
};
