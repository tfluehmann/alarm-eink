#pragma once
#include <string>

namespace dash {

// Platzhalter fuer fehlende Werte (NAN, unendlich)
constexpr const char* kMissingValue = "-";

// Schweizer Zahlenformat mit Apostroph als Tausendertrenner: 59'931.20
std::string formatNumber(double value, int decimals);

// Vorzeichenbehaftete Prozentangabe mit 2 Nachkommastellen: "+1.23 %"
std::string formatPercent(double value);

}  // namespace dash
