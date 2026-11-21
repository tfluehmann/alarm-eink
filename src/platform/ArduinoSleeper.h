#pragma once
#include <Arduino.h>

#include "core/ISleeper.h"

class ArduinoSleeper : public dash::ISleeper {
 public:
  void sleepMs(unsigned long ms) override { delay(ms); }
};
