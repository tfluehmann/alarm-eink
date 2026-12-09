#pragma once
#include <cstddef>
#include <cstdint>

namespace dash {

// I2C-Bus (Geraet: Arduino Wire; Tests: aufzeichnende Attrappe).
class II2cBus {
 public:
  virtual ~II2cBus() = default;
  // Sendet len Bytes an address. false, wenn das Geraet nicht bestaetigt (NACK).
  virtual bool write(uint8_t address, const uint8_t* data, size_t len) = 0;
  // Liest genau len Bytes von address. false, wenn weniger ankommen.
  virtual bool read(uint8_t address, uint8_t* data, size_t len) = 0;
};

}  // namespace dash
