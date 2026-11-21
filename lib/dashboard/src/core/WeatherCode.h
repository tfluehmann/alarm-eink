#pragma once
// WMO-Wettercodes (Open-Meteo) -> deutscher Text und Icon-Art.

namespace dash {

enum class WeatherIcon {
  Clear,         // 0
  PartlyCloudy,  // 1, 2
  Overcast,      // 3
  Fog,           // 45, 48
  LightRain,     // 51, 53, 56, 61, 80 (3 Tropfen)
  HeavyRain,     // alle uebrigen Codes inkl. unbekannter (4 Tropfen)
  Snow,          // 71..77, 85, 86
  Thunder,       // >= 95
};

const char* weatherText(int code);
WeatherIcon weatherIcon(int code);
// Anzahl Regentropfen im Icon (nur fuer LightRain/HeavyRain sinnvoll)
int rainDropCount(WeatherIcon icon);

}  // namespace dash
