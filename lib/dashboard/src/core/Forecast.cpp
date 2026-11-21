#include "core/Forecast.h"

#include <cstring>

#include "core/GermanText.h"

namespace dash {

int findForecastStart(const DayForecast* days, int count, const CivilDate& today) {
  char todayIso[11];
  formatIsoDate(today, todayIso, sizeof todayIso);
  int start = 0;
  while (start < count - 1 && strcmp(days[start].date, todayIso) < 0) start++;
  return start;
}

std::string forecastDayLabel(const char* dateIso, const CivilDate& today) {
  char todayIso[11], tomorrowIso[11];
  formatIsoDate(today, todayIso, sizeof todayIso);
  formatIsoDate(addDays(today, 1), tomorrowIso, sizeof tomorrowIso);

  if (strcmp(dateIso, todayIso) == 0) return "Heute";
  if (strcmp(dateIso, tomorrowIso) == 0) return "Morgen";
  CivilDate d;
  if (!parseIsoDate(dateIso, d)) return "";
  return shortDayDate(weekdayOf(d), d.day, d.month);
}

}  // namespace dash
