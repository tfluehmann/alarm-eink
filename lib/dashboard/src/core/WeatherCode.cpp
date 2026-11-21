#include "core/WeatherCode.h"

namespace dash {

const char* weatherText(int c) {
  if (c == 0) return "Klar";
  if (c == 1 || c == 2) return "Leicht bewölkt";
  if (c == 3) return "Bedeckt";
  if (c == 45 || c == 48) return "Nebel";
  if (c >= 51 && c <= 57) return "Nieselregen";
  if (c >= 61 && c <= 67) return "Regen";
  if (c >= 71 && c <= 77) return "Schnee";
  if (c >= 80 && c <= 82) return "Regenschauer";
  if (c == 85 || c == 86) return "Schneeschauer";
  if (c >= 95) return "Gewitter";
  return "-";
}

WeatherIcon weatherIcon(int c) {
  if (c == 0) return WeatherIcon::Clear;
  if (c == 1 || c == 2) return WeatherIcon::PartlyCloudy;
  if (c == 3) return WeatherIcon::Overcast;
  if (c == 45 || c == 48) return WeatherIcon::Fog;
  if (c >= 95) return WeatherIcon::Thunder;
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return WeatherIcon::Snow;
  if (c == 51 || c == 53 || c == 56 || c == 61 || c == 80) return WeatherIcon::LightRain;
  return WeatherIcon::HeavyRain;
}

int rainDropCount(WeatherIcon icon) { return icon == WeatherIcon::LightRain ? 3 : 4; }

}  // namespace dash
