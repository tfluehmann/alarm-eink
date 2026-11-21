#include "core/GermanText.h"

#include <cstdio>

namespace dash {

namespace {
const char* const kWeekdaysLong[] = {"Sonntag",    "Montag",  "Dienstag", "Mittwoch",
                                     "Donnerstag", "Freitag", "Samstag"};
const char* const kWeekdaysShort[] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};
const char* const kMonths[] = {"Januar", "Februar", "März",      "April",   "Mai",      "Juni",
                               "Juli",   "August",  "September", "Oktober", "November", "Dezember"};
const char* const kMonthsShort[] = {"Jan", "Feb", "Mär", "Apr", "Mai", "Jun",
                                    "Jul", "Aug", "Sep", "Okt", "Nov", "Dez"};
}  // namespace

const char* weekdayLong(int wday) { return (wday >= 0 && wday < 7) ? kWeekdaysLong[wday] : "?"; }
const char* weekdayShort(int wday) { return (wday >= 0 && wday < 7) ? kWeekdaysShort[wday] : "?"; }
const char* monthName(int month0) { return (month0 >= 0 && month0 < 12) ? kMonths[month0] : "?"; }
const char* monthShort(int month0) {
  return (month0 >= 0 && month0 < 12) ? kMonthsShort[month0] : "?";
}

std::string compactDate(const struct tm& t) {
  char buf[32];
  snprintf(buf, sizeof buf, "%s. %d. %s %02d", weekdayShort(t.tm_wday), t.tm_mday,
           monthShort(t.tm_mon), (t.tm_year + 1900) % 100);
  return buf;
}

std::string shortDayDate(int wday, int day, int month) {
  char buf[32];
  snprintf(buf, sizeof buf, "%s %d.%d.", weekdayShort(wday), day, month);
  return buf;
}

}  // namespace dash
