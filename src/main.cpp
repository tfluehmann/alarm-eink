// E-Ink Dashboard: Uhrzeit, Datum, Wetter, Sonne/UV/Pollen, Bitcoin, S&P 500, Gold, OeV,
// Raumklima (SCD41)
// Hardware: HINK-E075A07-A0 (7.5", 880x528, schwarz/weiss/rot, SSD1677) + Waveshare ESP32 Driver Board
//
// Diese Datei ist nur die "Composition Root": Sie verdrahtet die Hardware-Adapter
// (src/platform) mit der hardwareunabhaengigen Logik (lib/dashboard).

#include <Arduino.h>

#include "config.h"
#include "secrets.h"

#include "app/Dashboard.h"
#include "data/FetchCoordinator.h"
#include "data/FetcherGroup.h"
#include "data/Scd41Sensor.h"
#include "data/Providers.h"
#include "platform/ArduinoSleeper.h"
#include "platform/EpaperPanel.h"
#include "platform/Esp32I2cBus.h"
#include "platform/Esp32HttpClient.h"
#include "platform/Esp32Network.h"
#include "platform/SerialLogger.h"
#include "platform/SystemClock.h"
#include "ui/Layout.h"
#include "ui/Screen.h"
#include "ui/Widgets.h"

using namespace dash;

// ---------- Infrastruktur ----------
static SerialLogger logger;
static SystemClock systemClock;
static Esp32Network network(WIFI_SSID, WIFI_PASSWORD, WIFI_TX_POWER, logger);
static Esp32HttpClient http(logger);
static EpaperPanel panel;
static ArduinoSleeper sleeper;
static Esp32I2cBus i2c(I2C_SDA_PIN, I2C_SCL_PIN, 100000);

// ---------- Datenquellen (Abruf-Reihenfolge = Registrier-Reihenfolge) ----------
static WeatherProvider weather(http, logger, LATITUDE, LONGITUDE, WEATHER_INTERVAL_MIN);
static BitcoinProvider bitcoin(http, logger, BTC_INTERVAL_MIN);
static YahooQuoteProvider sp500(http, logger, "%5EGSPC", "S&P 500", SPX_INTERVAL_MIN);
// Gold-Future (COMEX), USD pro Feinunze. Handelstag 06:00-05:59 Schweizer Zeit.
static YahooQuoteProvider gold(http, logger, "GC%3DF", "Gold", GOLD_INTERVAL_MIN);
static PollenProvider pollen(http, logger, LATITUDE, LONGITUDE, POLLEN_INTERVAL_MIN);
static TransitProvider transit(http, logger, TRANSIT_STATION_ID, TRANSIT_INTERVAL_MIN,
                               TRANSIT_VIA);
static FetchCoordinator fetcher(network, systemClock, logger);
// Raumsensor: lokal am I2C-Bus, braucht kein WLAN
static Scd41Sensor indoor(i2c, sleeper, systemClock, logger, SCD41_TEMP_OFFSET_C,
                          SCD41_ALTITUDE_M);
static FetcherGroup allSources;  // Sensor + Web-Datenquellen

// ---------- Bildschirm (Zeichen-Reihenfolge = Registrier-Reihenfolge) ----------
static ClockWidget clockWidget(weather.data(), LOCATION_NAME);
static OutdoorWidget outdoorWidget(weather.data(), pollen.data());
static RectWidget divider(layout::kDividerX, layout::kDividerY, layout::kDividerW,
                          layout::kDividerH, Color::Accent);
static BitcoinWidget bitcoinWidget(bitcoin.data(), layout::marketBlockY(0));
static QuoteWidget sp500Widget(sp500.data(), layout::marketBlockY(1), "S&P 500", "");
static QuoteWidget goldWidget(gold.data(), layout::marketBlockY(2), "Gold (Unze)", "$ ");
static TransitWidget transitWidget(transit.data(), TRANSIT_STRIP_PREFIX, TRANSIT_WALK_MIN);
static IndoorWidget indoorWidget(indoor.data());
static ForecastWidget forecastWidget(weather.data());
static StatusWidget statusWidget(network, fetcher);
static Screen screen;

// ---------- Ablauf (Zeichnen + Abrufen) ----------
static_assert(DISPLAY_INTERVAL_MIN >= 1 && DISPLAY_INTERVAL_MIN <= 30,
              "DISPLAY_INTERVAL_MIN muss 1..30 sein");
static Dashboard dashboard(systemClock, network, allSources, panel, screen, sleeper,
                           DISPLAY_INTERVAL_MIN);

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nE-Ink Dashboard startet");

  panel.begin();
  i2c.begin();
  indoor.begin();

  // Die Register haben feste Kapazitaeten; ein Ueberlauf wuerde sonst still etwas weglassen.
  bool registered = true;
  registered &= fetcher.add(weather);
  registered &= fetcher.add(bitcoin);
  registered &= fetcher.add(sp500);
  registered &= fetcher.add(gold);
  registered &= fetcher.add(pollen);
  registered &= fetcher.add(transit);
  registered &= allSources.add(indoor);
  registered &= allSources.add(fetcher);

  registered &= screen.add(clockWidget);
  registered &= screen.add(outdoorWidget);
  registered &= screen.add(divider);
  registered &= screen.add(bitcoinWidget);
  registered &= screen.add(sp500Widget);
  registered &= screen.add(goldWidget);
  registered &= screen.add(transitWidget);
  registered &= screen.add(indoorWidget);
  registered &= screen.add(forecastWidget);
  registered &= screen.add(statusWidget);
  if (!registered) logger.logf("Warnung: Quelle oder Widget nicht registriert (Kapazitaet)\n");

  configTzTime(TZ_INFO, NTP_SERVER1, NTP_SERVER2);
  dashboard.start();
}

void loop() {
  dashboard.tick();
  delay(500);
}
