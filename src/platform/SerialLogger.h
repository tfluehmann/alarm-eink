#pragma once
#include <Arduino.h>

#include "data/ILogger.h"

class SerialLogger : public dash::ILogger {
 public:
  void write(const char* line) override { Serial.print(line); }
};
