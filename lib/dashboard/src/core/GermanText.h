#pragma once
// Deutsche Bezeichnungen fuer Datum und Wochentage.

#include <ctime>
#include <string>

namespace dash {

const char* weekdayLong(int wday);   // 0 = "Sonntag"
const char* weekdayShort(int wday);  // 0 = "So"
const char* monthName(int month0);   // 0 = "Januar"
const char* monthShort(int month0);  // 0 = "Jan", 2 = "Mär"

// "Sa. 21. Nov 26"
std::string compactDate(const struct tm& t);
// "Sa 21.11."
std::string shortDayDate(int wday, int day, int month);

}  // namespace dash
