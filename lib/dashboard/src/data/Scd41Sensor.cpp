#include "data/Scd41Sensor.h"

#include "core/Scd41Protocol.h"

namespace dash {

Scd41Sensor::Scd41Sensor(II2cBus& bus, ISleeper& sleeper, const IClock& clock, ILogger& log,
                         float temperatureOffsetC, uint16_t altitudeM)
    : bus_(bus), sleeper_(sleeper), clock_(clock), log_(log),
      temperatureOffsetC_(temperatureOffsetC), altitudeM_(altitudeM) {}

bool Scd41Sensor::command(uint16_t cmd) {
  uint8_t buf[2];
  const size_t n = scd41::encodeCommand(cmd, buf);
  return bus_.write(scd41::kAddress, buf, n);
}

bool Scd41Sensor::commandWithArgument(uint16_t cmd, uint16_t argument) {
  uint8_t buf[5];
  const size_t n = scd41::encodeCommandWithArgument(cmd, argument, buf);
  return bus_.write(scd41::kAddress, buf, n);
}

bool Scd41Sensor::request(uint16_t cmd, uint8_t* response, size_t len) {
  if (!command(cmd)) return false;
  sleeper_.sleepMs(scd41::kCommandDelayMs);
  return bus_.read(scd41::kAddress, response, len);
}

bool Scd41Sensor::begin() {
  started_ = false;
  // Eine evtl. noch laufende Messung (z.B. nach einem Neustart des ESP32) zuerst stoppen;
  // Offset und Hoehe lassen sich nur im Ruhezustand setzen.
  if (!command(scd41::kCmdStopPeriodicMeasurement)) {
    log_.logf("SCD41: keine Antwort an 0x%02X\n", scd41::kAddress);
    return false;
  }
  sleeper_.sleepMs(scd41::kStopDelayMs);

  if (!commandWithArgument(scd41::kCmdSetTemperatureOffset,
                           scd41::temperatureOffsetWord(temperatureOffsetC_))) {
    log_.logf("SCD41: Temperatur-Offset nicht gesetzt\n");
    return false;
  }
  sleeper_.sleepMs(scd41::kCommandDelayMs);

  if (!commandWithArgument(scd41::kCmdSetSensorAltitude, altitudeM_)) {
    log_.logf("SCD41: Hoehe nicht gesetzt\n");
    return false;
  }
  sleeper_.sleepMs(scd41::kCommandDelayMs);

  if (!command(scd41::kCmdStartPeriodicMeasurement)) {
    log_.logf("SCD41: Messung nicht gestartet\n");
    return false;
  }
  started_ = true;
  log_.logf("SCD41: Messung gestartet (Offset %.1f C, Hoehe %u m)\n", temperatureOffsetC_,
            static_cast<unsigned>(altitudeM_));
  return true;
}

void Scd41Sensor::update(bool force) {
  const time_t now = clock_.now();
  if (!force && polledOnce_ && now - lastPoll_ < kPollIntervalSec) return;
  polledOnce_ = true;
  lastPoll_ = now;

  if (!started_ && !begin()) return;

  uint8_t status[3];
  bool ready = false;
  if (!request(scd41::kCmdGetDataReadyStatus, status, sizeof status) ||
      !scd41::decodeDataReady(status, ready)) {
    log_.logf("SCD41: Status nicht lesbar\n");
    started_ = false;  // beim naechsten Mal neu initialisieren (z.B. Stecker gezogen)
    return;
  }
  if (!ready) return;

  uint8_t raw[9];
  scd41::Measurement m;
  if (!request(scd41::kCmdReadMeasurement, raw, sizeof raw) ||
      !scd41::decodeMeasurement(raw, m)) {
    log_.logf("SCD41: Messung ungueltig\n");
    return;
  }
  data_.valid = true;
  data_.co2 = m.co2;
  data_.temperature = m.temperature;
  data_.humidity = m.humidity;
  data_.measuredAt = now;
  log_.logf("Raum: %u ppm, %.1f C, %.0f %%\n", static_cast<unsigned>(m.co2), m.temperature,
            m.humidity);
}

}  // namespace dash
