#pragma once
// Auswahl und Beschriftung der Prognose-Tage.

#include <string>

#include "core/CivilDate.h"
#include "core/Models.h"

namespace dash {

// Index des ersten Tages mit Datum >= heute (hoechstens count - 1).
int findForecastStart(const DayForecast* days, int count, const CivilDate& today);

// "Heute", "Morgen", sonst "Mo 23.11."; leer bei ungueltigem Datum.
std::string forecastDayLabel(const char* dateIso, const CivilDate& today);

}  // namespace dash
