#include "core/Format.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace dash {

std::string formatNumber(double value, int decimals) {
  if (!std::isfinite(value)) return kMissingValue;
  char buf[64];
  snprintf(buf, sizeof buf, "%.*f", decimals, std::fabs(value));
  const char* dot = strchr(buf, '.');
  const size_t intLen = dot ? static_cast<size_t>(dot - buf) : strlen(buf);

  std::string out;
  out.reserve(sizeof buf + 12);
  if (value < 0) out += '-';
  for (size_t i = 0; i < intLen; i++) {
    out += buf[i];
    const size_t rest = intLen - i - 1;
    if (rest > 0 && rest % 3 == 0) out += '\'';
  }
  if (dot) out += dot;
  return out;
}

std::string formatPercent(double value) {
  if (!std::isfinite(value)) return kMissingValue;
  char buf[24];
  snprintf(buf, sizeof buf, "%+.2f %%", value);
  return buf;
}

}  // namespace dash
