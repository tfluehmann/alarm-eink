#pragma once
// I2C-Protokoll des Sensirion SCD41 (CO2 / Temperatur / Feuchte), ohne Hardware-Zugriff.
// Quelle: Sensirion SCD4x-Datenblatt. Jedes 16-Bit-Datenwort wird von einer CRC-8 gefolgt.

#include <cstddef>
#include <cstdint>

namespace dash {
namespace scd41 {

constexpr uint8_t kAddress = 0x62;

constexpr uint16_t kCmdStartPeriodicMeasurement = 0x21B1;
constexpr uint16_t kCmdReadMeasurement = 0xEC05;
constexpr uint16_t kCmdStopPeriodicMeasurement = 0x3F86;
constexpr uint16_t kCmdSetTemperatureOffset = 0x241D;
constexpr uint16_t kCmdSetSensorAltitude = 0x2427;
constexpr uint16_t kCmdGetDataReadyStatus = 0xE4B8;

// Wartezeiten laut Datenblatt (ms)
constexpr unsigned long kStopDelayMs = 500;
constexpr unsigned long kCommandDelayMs = 1;

// CRC-8, Polynom 0x31, Startwert 0xFF (CRC von 0xBEEF = 0x92)
uint8_t crc8(const uint8_t* data, size_t len);

// Befehl ohne Argument: 2 Bytes. Rueckgabe: Anzahl Bytes in out.
size_t encodeCommand(uint16_t command, uint8_t* out);
// Befehl mit einem Argument: 2 Bytes Befehl + 2 Bytes Wert + CRC = 5 Bytes.
size_t encodeCommandWithArgument(uint16_t command, uint16_t argument, uint8_t* out);

// Temperatur-Offset in °C -> Datenwort (offset * 65535 / 175, auf 0..20 °C begrenzt)
uint16_t temperatureOffsetWord(float offsetC);

// Antwort von get_data_ready_status (3 Bytes). false bei CRC-Fehler.
bool decodeDataReady(const uint8_t* raw, bool& ready);

struct Measurement {
  uint16_t co2 = 0;          // ppm
  float temperature = 0.0f;  // °C
  float humidity = 0.0f;     // % rF
};

// Antwort von read_measurement (9 Bytes). false bei CRC-Fehler oder CO2 = 0 (ungueltig).
bool decodeMeasurement(const uint8_t* raw, Measurement& out);

}  // namespace scd41
}  // namespace dash
