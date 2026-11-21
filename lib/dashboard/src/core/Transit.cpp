#include "core/Transit.h"

#include <cstring>

namespace dash {

time_t effectiveDeparture(const Departure& d) { return d.scheduled + d.delayMin * 60L; }

int selectUpcoming(const TransitData& data, time_t now, int leadMinutes, int maxCount,
                   int* outIdx) {
  if (!data.valid) return 0;
  const time_t earliest = now + leadMinutes * 60L;
  int n = 0;
  for (int i = 0; i < data.count && i < kMaxDepartures && n < maxCount; i++) {
    const Departure& d = data.departures[i];
    if (effectiveDeparture(d) >= earliest) outIdx[n++] = i;
  }
  return n;
}

std::string lineLabel(const Departure& d) {
  const bool numberOnly = strcmp(d.category, "B") == 0 || strcmp(d.category, "T") == 0 ||
                          strcmp(d.category, "BUS") == 0 || strcmp(d.category, "TRAM") == 0 ||
                          d.category[0] == '\0';
  if (numberOnly) return d.line;
  return std::string(d.category) + d.line;
}

const char* stripPrefix(const char* text, const char* prefix) {
  if (!text) return "";
  if (!prefix || !*prefix) return text;
  const size_t n = strlen(prefix);
  return strncmp(text, prefix, n) == 0 && text[n] != '\0' ? text + n : text;
}

std::string beforeComma(const char* text) {
  if (!text) return "";
  const char* comma = strstr(text, ", ");
  return comma ? std::string(text, comma - text) : std::string(text);
}

}  // namespace dash
