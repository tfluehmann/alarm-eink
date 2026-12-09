#include "core/Scd41Protocol.h"

#include <cmath>

namespace dash {
namespace scd41 {

uint8_t crc8(const uint8_t* data, size_t len) {
  uint8_t crc = 0xFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++)
      crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x31) : static_cast<uint8_t>(crc << 1);
  }
  return crc;
}

size_t encodeCommand(uint16_t command, uint8_t* out) {
  out[0] = static_cast<uint8_t>(command >> 8);
  out[1] = static_cast<uint8_t>(command & 0xFF);
  return 2;
}

size_t encodeCommandWithArgument(uint16_t command, uint16_t argument, uint8_t* out) {
  encodeCommand(command, out);
  out[2] = static_cast<uint8_t>(argument >> 8);
  out[3] = static_cast<uint8_t>(argument & 0xFF);
  out[4] = crc8(out + 2, 2);
  return 5;
}

uint16_t temperatureOffsetWord(float offsetC) {
  if (!std::isfinite(offsetC) || offsetC < 0.0f) offsetC = 0.0f;
  if (offsetC > 20.0f) offsetC = 20.0f;
  return static_cast<uint16_t>(std::lround(offsetC * 65535.0f / 175.0f));
}

namespace {
// Liest ein Datenwort (2 Bytes + CRC); false bei CRC-Fehler.
bool word(const uint8_t* raw, uint16_t& out) {
  if (crc8(raw, 2) != raw[2]) return false;
  out = static_cast<uint16_t>((raw[0] << 8) | raw[1]);
  return true;
}
}  // namespace

bool decodeDataReady(const uint8_t* raw, bool& ready) {
  uint16_t status;
  if (!word(raw, status)) return false;
  ready = (status & 0x07FF) != 0;  // untere 11 Bit = 0 -> keine neue Messung
  return true;
}

bool decodeMeasurement(const uint8_t* raw, Measurement& out) {
  uint16_t co2, t, rh;
  if (!word(raw, co2) || !word(raw + 3, t) || !word(raw + 6, rh)) return false;
  if (co2 == 0) return false;
  out.co2 = co2;
  out.temperature = -45.0f + 175.0f * static_cast<float>(t) / 65535.0f;
  out.humidity = 100.0f * static_cast<float>(rh) / 65535.0f;
  return true;
}

}  // namespace scd41
}  // namespace dash
