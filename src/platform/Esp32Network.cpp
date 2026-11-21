#include "Esp32Network.h"

bool Esp32Network::ensureConnected() {
  if (isConnected()) return true;
  log_.logf("Verbinde mit WLAN \"%s\" ...\n", ssid_);
  WiFi.mode(WIFI_STA);
  // Reduzierte Sendeleistung = kleinere Stromspitze (verhindert Brownout-Resets
  // bei schwachen USB-Netzteilen/Kabeln). Reicht fuer normale Wohnungen.
  WiFi.setTxPower(txPower_);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid_, password_);
  WiFi.setTxPower(txPower_);
  for (int i = 0; i < 40 && !isConnected(); i++) delay(500);
  if (isConnected()) {
    log_.logf("WLAN verbunden, IP %s\n", WiFi.localIP().toString().c_str());
    return true;
  }
  log_.logf("WLAN-Verbindung fehlgeschlagen\n");
  return false;
}
