#include "core/YahooClose.h"

namespace dash {

CloseSelection selectLastCompletedClose(const DailyClose* bars, int count,
                                        const TradingPeriod& regular, time_t now) {
  CloseSelection result;
  if (bars == nullptr || count < 2) return result;

  int last = count - 1;
  const bool trading = now >= regular.start && now < regular.end;
  if (trading && bars[last].timestamp >= regular.start) last--;
  if (last < 1) return result;

  const float close = bars[last].close;
  const float prev = bars[last - 1].close;
  if (!std::isfinite(close) || !std::isfinite(prev) || prev <= 0.0f) return result;
  result.ok = true;
  result.close = close;
  result.changePct = (close / prev - 1.0f) * 100.0f;
  result.closeTime = bars[last].timestamp;
  return result;
}

}  // namespace dash
