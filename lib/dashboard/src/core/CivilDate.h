#pragma once
// Kalenderrechnung ohne Zeitzone (proleptischer gregorianischer Kalender).

#include <cstddef>
#include <ctime>

namespace dash {

struct CivilDate {
  int year = 1970;
  int month = 1;  // 1..12
  int day = 1;    // 1..31
};

bool operator==(const CivilDate& a, const CivilDate& b);

// "YYYY-MM-DD" -> Datum. false, wenn nicht drei Zahlen gelesen werden konnten.
bool parseIsoDate(const char* text, CivilDate& out);
// Datum -> "YYYY-MM-DD" (out braucht mind. 11 Zeichen)
void formatIsoDate(const CivilDate& date, char* out, size_t len);

CivilDate civilFromTm(const struct tm& t);
long daysFromCivil(const CivilDate& date);  // Tage seit 1970-01-01
CivilDate civilFromDays(long days);
CivilDate addDays(const CivilDate& date, int days);
int weekdayOf(const CivilDate& date);  // 0 = Sonntag ... 6 = Samstag

}  // namespace dash
