#include "core/CivilDate.h"

#include <cstdio>

namespace dash {

bool operator==(const CivilDate& a, const CivilDate& b) {
  return a.year == b.year && a.month == b.month && a.day == b.day;
}

bool parseIsoDate(const char* text, CivilDate& out) {
  if (text == nullptr) return false;
  int y, m, d;
  if (sscanf(text, "%d-%d-%d", &y, &m, &d) != 3) return false;
  out = CivilDate{y, m, d};
  return true;
}

void formatIsoDate(const CivilDate& date, char* out, size_t len) {
  snprintf(out, len, "%04d-%02d-%02d", date.year, date.month, date.day);
}

CivilDate civilFromTm(const struct tm& t) {
  return CivilDate{t.tm_year + 1900, t.tm_mon + 1, t.tm_mday};
}

// Algorithmen nach Howard Hinnant ("chrono-Compatible Low-Level Date Algorithms")
long daysFromCivil(const CivilDate& date) {
  const long y = date.year - (date.month <= 2 ? 1 : 0);
  const long era = (y >= 0 ? y : y - 399) / 400;
  const long yoe = y - era * 400;
  const long mp = (date.month + 9) % 12;
  const long doy = (153 * mp + 2) / 5 + date.day - 1;
  const long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

CivilDate civilFromDays(long days) {
  days += 719468;
  const long era = (days >= 0 ? days : days - 146096) / 146097;
  const long doe = days - era * 146097;
  const long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const long mp = (5 * doy + 2) / 153;
  const int d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
  const int m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
  const int y = static_cast<int>(yoe + era * 400 + (m <= 2 ? 1 : 0));
  return CivilDate{y, m, d};
}

CivilDate addDays(const CivilDate& date, int days) {
  return civilFromDays(daysFromCivil(date) + days);
}

int weekdayOf(const CivilDate& date) {
  const long z = daysFromCivil(date);
  return static_cast<int>(z >= -4 ? (z + 4) % 7 : (z + 5) % 7 + 6);  // 1970-01-01 = Do
}

}  // namespace dash
