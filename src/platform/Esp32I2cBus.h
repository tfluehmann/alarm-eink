#pragma once
// I2C ueber Arduino Wire (ESP32).

#include <Arduino.h>
#include <Wire.h>

#include "data/II2cBus.h"

class Esp32I2cBus : public dash::II2cBus {
 public:
  Esp32I2cBus(int sdaPin, int sclPin, uint32_t frequencyHz)
      : sda_(sdaPin), scl_(sclPin), frequency_(frequencyHz) {}

  void begin() { Wire.begin(sda_, scl_, frequency_); }

  bool write(uint8_t address, const uint8_t* data, size_t len) override {
    Wire.beginTransmission(address);
    Wire.write(data, len);
    return Wire.endTransmission() == 0;
  }

  bool read(uint8_t address, uint8_t* data, size_t len) override {
    if (Wire.requestFrom(static_cast<uint16_t>(address), len) != len) return false;
    for (size_t i = 0; i < len; i++) data[i] = static_cast<uint8_t>(Wire.read());
    return true;
  }

 private:
  int sda_, scl_;
  uint32_t frequency_;
};
