#include "core/Exposure.h"

#include <cmath>

namespace dash {

const char* uvCategory(float uvIndex) {
  if (!std::isfinite(uvIndex)) return "-";
  const float uv = std::round(uvIndex);
  if (uv < 3) return "niedrig";
  if (uv < 6) return "mässig";
  if (uv < 8) return "hoch";
  if (uv < 11) return "sehr hoch";
  return "extrem";
}

namespace {
// Untergrenzen fuer schwach / maessig / stark / sehr stark (Koerner/m3)
struct Thresholds {
  float weak, moderate, strong, veryStrong;
};

Thresholds thresholdsFor(PollenType type) {
  switch (type) {
    case PollenType::Alder:
    case PollenType::Birch:
      return {1, 10, 70, 300};
    case PollenType::Grass:
      return {1, 20, 50, 150};
    case PollenType::Mugwort:
    case PollenType::Ragweed:
      return {1, 6, 15, 50};
  }
  return {1, 10, 70, 300};
}
}  // namespace

PollenLevel pollenLevel(PollenType type, float grainsPerM3) {
  if (!std::isfinite(grainsPerM3)) return PollenLevel::None;
  const Thresholds t = thresholdsFor(type);
  if (grainsPerM3 >= t.veryStrong) return PollenLevel::VeryStrong;
  if (grainsPerM3 >= t.strong) return PollenLevel::Strong;
  if (grainsPerM3 >= t.moderate) return PollenLevel::Moderate;
  if (grainsPerM3 >= t.weak) return PollenLevel::Weak;
  return PollenLevel::None;
}

const char* pollenLevelText(PollenLevel level) {
  switch (level) {
    case PollenLevel::None:
      return "keine";
    case PollenLevel::Weak:
      return "schwach";
    case PollenLevel::Moderate:
      return "mässig";
    case PollenLevel::Strong:
      return "stark";
    case PollenLevel::VeryStrong:
      return "sehr stark";
  }
  return "-";
}

const char* pollenName(PollenType type) {
  switch (type) {
    case PollenType::Alder:
      return "Erle";
    case PollenType::Birch:
      return "Birke";
    case PollenType::Grass:
      return "Gräser";
    case PollenType::Mugwort:
      return "Beifuss";
    case PollenType::Ragweed:
      return "Ambrosia";
  }
  return "-";
}

PollenSummary strongestPollen(const PollenData& data) {
  PollenSummary best;
  for (int i = 0; i < kPollenTypes; i++) {
    const PollenType type = static_cast<PollenType>(i);
    const PollenLevel level = pollenLevel(type, data.dailyMax[i]);
    if (level > best.level) best = PollenSummary{level, type};
  }
  return best;
}

const char* co2Category(int ppm) {
  if (ppm <= 0) return "-";
  if (ppm < 1000) return "gut";
  if (ppm < 2000) return "lüften";
  return "schlecht";
}

}  // namespace dash
