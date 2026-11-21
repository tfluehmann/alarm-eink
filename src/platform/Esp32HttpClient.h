#pragma once
#include "data/IHttpClient.h"
#include "data/ILogger.h"

// HTTPS-GET mit WiFiClientSecure/HTTPClient, JSON direkt aus dem Stream geparst.
class Esp32HttpClient : public dash::IHttpClient {
 public:
  explicit Esp32HttpClient(dash::ILogger& log) : log_(log) {}
  bool getJson(const char* url, JsonDocument& doc, const JsonDocument* filter) override;

 private:
  dash::ILogger& log_;
};
