#pragma once
// Raumsensor SCD41 (CO2 / Temperatur / Feuchte) am I2C-Bus. Wird wie eine Datenquelle
// regelmaessig aktualisiert, braucht aber kein WLAN.

#include <cstdint>

#include "core/IClock.h"
#include "core/ISleeper.h"
#include "core/Models.h"
#include "data/IFetcher.h"
#include "data/II2cBus.h"
#include "data/ILogger.h"

namespace dash {

class Scd41Sensor : public IFetcher {
 public:
  // Hoechstens so oft auslesen (der Sensor misst alle 5 s).
  static constexpr int kPollIntervalSec = 30;

  // temperatureOffsetC: Eigenerwaermung, die der Sensor abzieht (Werkseinstellung 4 °C).
  // altitudeM: Hoehe ueber Meer fuer die Druckkompensation der CO2-Messung.
  Scd41Sensor(II2cBus& bus, ISleeper& sleeper, const IClock& clock, ILogger& log,
              float temperatureOffsetC, uint16_t altitudeM);

  // Stoppt eine laufende Messung, setzt Offset und Hoehe und startet die periodische
  // Messung. false, wenn der Sensor nicht antwortet (wird beim naechsten update erneut versucht).
  bool begin();

  // Liest eine neue Messung, falls vorhanden (hoechstens alle kPollIntervalSec Sekunden,
  // force: sofort). Bei Fehlern bleiben die bisherigen Daten erhalten.
  void update(bool force) override;

  const IndoorData& data() const { return data_; }
  bool started() const { return started_; }

 private:
  bool command(uint16_t cmd);
  bool commandWithArgument(uint16_t cmd, uint16_t argument);
  bool request(uint16_t cmd, uint8_t* response, size_t len);

  II2cBus& bus_;
  ISleeper& sleeper_;
  const IClock& clock_;
  ILogger& log_;
  float temperatureOffsetC_;
  uint16_t altitudeM_;
  bool started_ = false;
  bool polledOnce_ = false;
  time_t lastPoll_ = 0;
  IndoorData data_;
};

}  // namespace dash
