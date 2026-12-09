#include "Esp32HttpClient.h"

#include <HTTPClient.h>
#include <WiFiClientSecure.h>

bool Esp32HttpClient::getJson(const char* url, JsonDocument& doc, const JsonDocument* filter) {
  WiFiClientSecure client;
  client.setHandshakeTimeout(15);  // Sekunden (Standard 120 s wuerde loop() blockieren)
  client.setInsecure();  // kein Zertifikats-Check (oeffentliche, nicht-sensitive Daten)
  HTTPClient http;
  http.useHTTP10(true);  // kein chunked encoding -> direkt aus dem Stream parsen
  http.setTimeout(15000);
  http.setUserAgent("Mozilla/5.0 (ESP32 eInk Dashboard)");
  if (!http.begin(client, url)) {
    log_.logf("HTTP begin fehlgeschlagen fuer %s\n", url);
    return false;
  }
  const int code = http.GET();
  if (code != HTTP_CODE_OK) {
    log_.logf("HTTP %d fuer %s\n", code, url);
    http.end();
    return false;
  }
  const DeserializationError err =
      filter ? deserializeJson(doc, http.getStream(), DeserializationOption::Filter(*filter))
             : deserializeJson(doc, http.getStream());
  http.end();
  if (err) {
    log_.logf("JSON-Fehler (%s) fuer %s\n", err.c_str(), url);
    return false;
  }
  return true;
}
