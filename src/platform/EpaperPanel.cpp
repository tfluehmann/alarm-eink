#include "EpaperPanel.h"

#include <Arduino.h>
#include <GxEPD2_3C.h>
#include <SPI.h>
#include <U8g2_for_Adafruit_GFX.h>

#include "GxEpdCanvas.h"

namespace {
// ---------- Pins des Waveshare ESP32 Driver Boards ----------
const int PIN_SCK = 13;
const int PIN_MISO = 12;
const int PIN_MOSI = 14;
const int PIN_CS = 15;
const int PIN_DC = 27;
const int PIN_RST = 26;
const int PIN_BUSY = 25;

// HINK-E075A07-A0 = GDEH075Z90-kompatibel (880x528, SSD1677, 3 Farben).
// Puffer in 4 Seiten (HEIGHT / 4), damit genug RAM fuer WLAN/TLS bleibt.
GxEPD2_3C<GxEPD2_750c_Z90, GxEPD2_750c_Z90::HEIGHT / 4> display(
    GxEPD2_750c_Z90(PIN_CS, PIN_DC, PIN_RST, PIN_BUSY));

U8G2_FOR_ADAFRUIT_GFX u8g2;
SPIClass hspi(HSPI);
GxEpdCanvas canvas(display, u8g2);
}  // namespace

void EpaperPanel::begin() {
  // Waveshare-Board hat nicht-standardmaessige SPI-Pins -> HSPI umlegen
  hspi.begin(PIN_SCK, PIN_MISO, PIN_MOSI, PIN_CS);
  display.epd2.selectSPI(hspi, SPISettings(4000000, MSBFIRST, SPI_MODE0));
  display.init(115200, true, 2, false);
  display.setRotation(0);

  u8g2.begin(display);
  u8g2.setFontMode(1);
  u8g2.setForegroundColor(GxEPD_BLACK);
  u8g2.setBackgroundColor(GxEPD_WHITE);
}

void EpaperPanel::show(const dash::Screen& screen, const dash::RenderContext& ctx) {
  display.setFullWindow();
  display.firstPage();
  do {
    screen.draw(canvas, ctx);
  } while (display.nextPage());
  display.powerOff();
}
