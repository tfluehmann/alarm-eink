#pragma once
#include <WiFi.h>

#include "data/ILogger.h"
#include "data/INetwork.h"

class Esp32Network : public dash::INetwork {
 public:
  Esp32Network(const char* ssid, const char* password, wifi_power_t txPower, dash::ILogger& log)
      : ssid_(ssid), password_(password), txPower_(txPower), log_(log) {}
  bool ensureConnected() override;
  bool isConnected() const override { return WiFi.status() == WL_CONNECTED; }

 private:
  const char* ssid_;
  const char* password_;
  wifi_power_t txPower_;
  dash::ILogger& log_;
};
