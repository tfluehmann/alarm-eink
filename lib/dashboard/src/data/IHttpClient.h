#pragma once
#include <ArduinoJson.h>

namespace dash {

// Laedt eine URL per HTTP GET und parst die Antwort direkt in doc.
// false bei Verbindungsfehler, HTTP-Status != 200 oder ungueltigem JSON.
// filter (optional): nur diese Felder speichern (ArduinoJson DeserializationOption::Filter).
class IHttpClient {
 public:
  virtual ~IHttpClient() = default;
  virtual bool getJson(const char* url, JsonDocument& doc, const JsonDocument* filter) = 0;
};

}  // namespace dash
