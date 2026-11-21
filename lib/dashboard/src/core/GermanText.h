#pragma once
// Deutsche Bezeichnungen fuer Datum und Wochentage.

#include <ctime>
#include <string>

namespace dash {

const char* weekdayLong(int wday);   // 0 = "Sonntag"
const char* weekdayShort(int wday);  // 0 = "So"
const char* monthName(int month0);   // 0 = "Januar"

// "Samstag, 21. November 2026"
std::string longDate(const struct tm& t);
// "Sa 21.11."
std::string shortDayDate(int wday, int day, int month);

}  // namespace dash
