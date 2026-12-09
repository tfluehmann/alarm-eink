#pragma once
// Einstufung von UV-Index, Pollenbelastung und Raumluft (deutsche Texte).

#include "core/Models.h"

namespace dash {

// WHO-Skala: <3 niedrig, <6 maessig, <8 hoch, <11 sehr hoch, sonst extrem.
// Bewertet wird der auf eine Ganzzahl gerundete Wert (so wie er angezeigt wird).
const char* uvCategory(float uvIndex);

enum class PollenLevel : uint8_t { None, Weak, Moderate, Strong, VeryStrong };

// Stufe nach Konzentration (Koerner/m3). Die Schwellen sind je Pollenart verschieden
// und an die Skalen von MeteoSchweiz angelehnt. NAN und < 1 -> None.
PollenLevel pollenLevel(PollenType type, float grainsPerM3);
const char* pollenLevelText(PollenLevel level);  // "keine", "schwach", ..., "sehr stark"
const char* pollenName(PollenType type);         // "Erle", "Birke", "Gräser", ...

struct PollenSummary {
  PollenLevel level = PollenLevel::None;
  PollenType type = PollenType::Alder;
};

// Pollenart mit der hoechsten Stufe (bei Gleichstand die erste in PollenType-Reihenfolge).
PollenSummary strongestPollen(const PollenData& data);

// CO2 in der Raumluft, angelehnt an das Umweltbundesamt:
// < 1000 ppm "gut", < 2000 ppm "lüften", sonst "schlecht"; <= 0 -> "-".
const char* co2Category(int ppm);

}  // namespace dash
