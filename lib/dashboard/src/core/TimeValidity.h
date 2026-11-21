#pragma once
#include <ctime>

namespace dash {

// Zeitstempel vor Nov. 2023 gelten als "noch nicht per NTP gesetzt".
constexpr time_t kPlausibleEpoch = 1700000000;

inline bool isPlausibleTime(time_t t) { return t > kPlausibleEpoch; }

}  // namespace dash
