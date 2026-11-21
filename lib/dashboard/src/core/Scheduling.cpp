#include "core/Scheduling.h"

namespace dash {

namespace {
constexpr time_t kMinRetrySeconds = 60;
}  // namespace

bool isInFetchWindow(int second) { return second >= 20 && second < 50; }

bool isIntervalElapsed(const FetchState& s, int intervalMin, time_t now) {
  return s.lastOk == 0 || now - s.lastOk >= static_cast<time_t>(intervalMin) * 60;
}

bool isFetchDue(const FetchState& s, int intervalMin, time_t now) {
  if (now - s.lastTry < kMinRetrySeconds) return false;
  return isIntervalElapsed(s, intervalMin, now);
}

bool RedrawPolicy::shouldRedraw(int minute, bool timeValid) const {
  const bool first = lastDrawnMinute_ < 0 || (!drewWithValidTime_ && timeValid);
  const bool due = minute != lastDrawnMinute_ && minute % intervalMin_ == 0;
  return first || due;
}

void RedrawPolicy::markDrawn(int minute, bool timeValid) {
  lastDrawnMinute_ = minute;
  drewWithValidTime_ = timeValid;
}

}  // namespace dash
