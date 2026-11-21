// E-Ink Dashboard: Uhrzeit, Datum, 5-Tage-Wetter, Bitcoin, S&P 500, Gold
// Hardware: HINK-E075A07-A0 (7.5", 880x528, schwarz/weiss/rot, SSD1677) + Waveshare ESP32 Driver Board
//
// Diese Datei ist nur die "Composition Root": Sie verdrahtet die Hardware-Adapter
// (src/platform) mit der hardwareunabhaengigen Logik (lib/dashboard).

#include <Arduino.h>

#include "config.h"
#include "secrets.h"

#include "app/Dashboard.h"
#include "data/FetchCoordinator.h"
#include "data/Providers.h"
#include "platform/ArduinoSleeper.h"
#include "platform/EpaperPanel.h"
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

// ---------- Datenquellen (Abruf-Reihenfolge = Registrier-Reihenfolge) ----------
static WeatherProvider weather(http, logger, LATITUDE, LONGITUDE, WEATHER_INTERVAL_MIN);
static BitcoinProvider bitcoin(http, logger, BTC_INTERVAL_MIN);
static YahooQuoteProvider sp500(http, logger, "%5EGSPC", "S&P 500", SPX_INTERVAL_MIN);
// Gold-Future (COMEX), USD pro Feinunze. Handelstag 06:00-05:59 Schweizer Zeit.
static YahooQuoteProvider gold(http, logger, "GC%3DF", "Gold", GOLD_INTERVAL_MIN);
static FetchCoordinator fetcher(network, systemClock, logger);

// ---------- Bildschirm (Zeichen-Reihenfolge = Registrier-Reihenfolge) ----------
static ClockWidget clockWidget(weather.data(), LOCATION_NAME);
static RectWidget divider(layout::kDividerX, layout::kDividerY, layout::kDividerW,
                          layout::kDividerH, Color::Accent);
static BitcoinWidget bitcoinWidget(bitcoin.data(), layout::marketBlockY(0));
static QuoteWidget sp500Widget(sp500.data(), layout::marketBlockY(1), "S&P 500", "");
static QuoteWidget goldWidget(gold.data(), layout::marketBlockY(2), "Gold (Unze)", "$ ");
static ForecastWidget forecastWidget(weather.data());
static StatusWidget statusWidget(network, fetcher);
static Screen screen;

// ---------- Ablauf (Zeichnen + Abrufen) ----------
static Dashboard dashboard(systemClock, network, fetcher, panel, screen, sleeper,
                           DISPLAY_INTERVAL_MIN);

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nE-Ink Dashboard startet");

  panel.begin();

  fetcher.add(weather);
  fetcher.add(bitcoin);
  fetcher.add(sp500);
  fetcher.add(gold);

  screen.add(clockWidget);
  screen.add(divider);
  screen.add(bitcoinWidget);
  screen.add(sp500Widget);
  screen.add(goldWidget);
  screen.add(forecastWidget);
  screen.add(statusWidget);

  configTzTime(TZ_INFO, NTP_SERVER1, NTP_SERVER2);
  dashboard.start();
}

void loop() {
  dashboard.tick();
  delay(500);
}
