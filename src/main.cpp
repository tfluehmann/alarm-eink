// E-Ink Dashboard: Uhrzeit, Datum, 5-Tage-Wetter, Bitcoin, S&P 500
// Hardware: HINK-E075A07-A0 (7.5", 880x528, schwarz/weiss/rot, SSD1677) + Waveshare ESP32 Driver Board

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <GxEPD2_3C.h>
#include <U8g2_for_Adafruit_GFX.h>
#include <time.h>
#include <math.h>

#include "config.h"
#include "secrets.h"

// ---------- Pins des Waveshare ESP32 Driver Boards ----------
static const int PIN_SCK  = 13;
static const int PIN_MOSI = 14;
static const int PIN_CS   = 15;
static const int PIN_DC   = 27;
static const int PIN_RST  = 26;
static const int PIN_BUSY = 25;

// HINK-E075A07-A0 = GDEH075Z90-kompatibel (880x528, SSD1677, 3 Farben).
// Puffer in 4 Seiten (HEIGHT / 4), damit genug RAM fuer WLAN/TLS bleibt.
GxEPD2_3C<GxEPD2_750c_Z90, GxEPD2_750c_Z90::HEIGHT / 4> display(
    GxEPD2_750c_Z90(PIN_CS, PIN_DC, PIN_RST, PIN_BUSY));

static const uint16_t ACCENT = GxEPD_RED;  // Farbe fuer Trennlinien und Ueberschriften
U8G2_FOR_ADAFRUIT_GFX u8g2;
SPIClass hspi(HSPI);

// ---------- Daten ----------
static const int FORECAST_DAYS = 6;  // 6 holen, damit nach Mitternacht trotzdem 5 ab heute da sind

struct DayForecast {
  char date[11];  // "YYYY-MM-DD"
  int code;
  float tmax, tmin;
  int rain;  // Niederschlagswahrscheinlichkeit in %
};

struct {
  bool valid = false;
  float curTemp = NAN;
  int curCode = -1;
  DayForecast days[FORECAST_DAYS];
} weather;

struct {
  bool valid = false;
  float usd = NAN, chf = NAN, change24h = NAN;
} btc;

// Tages-Schlusskurs von Yahoo Finance (S&P 500, Gold)
struct Quote {
  bool valid = false;
  float close = NAN, changePct = NAN;
  time_t closeTime = 0;
};
Quote spx, gold;

struct Source {
  time_t lastOk = 0;
  time_t lastTry = 0;
  int intervalMin;
};
Source srcWeather{0, 0, WEATHER_INTERVAL_MIN};
Source srcBtc{0, 0, BTC_INTERVAL_MIN};
Source srcSpx{0, 0, SPX_INTERVAL_MIN};
Source srcGold{0, 0, GOLD_INTERVAL_MIN};

static const char* WEEKDAYS_LONG[]  = {"Sonntag", "Montag", "Dienstag", "Mittwoch",
                                       "Donnerstag", "Freitag", "Samstag"};
static const char* WEEKDAYS_SHORT[] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};
static const char* MONTHS[] = {"Januar", "Februar", "März",     "April",   "Mai",      "Juni",
                               "Juli",   "August",  "September", "Oktober", "November", "Dezember"};

// ======================================================================
// Hilfsfunktionen
// ======================================================================

// Schweizer Zahlenformat: 59'931.20
String fmtNum(double v, int decimals) {
  char buf[32];
  snprintf(buf, sizeof buf, "%.*f", decimals, fabs(v));
  const char* dot = strchr(buf, '.');
  int intLen = dot ? (int)(dot - buf) : (int)strlen(buf);
  String out;
  if (v < 0) out += '-';
  for (int i = 0; i < intLen; i++) {
    out += buf[i];
    int rest = intLen - i - 1;
    if (rest > 0 && rest % 3 == 0) out += '\'';
  }
  if (dot) out += dot;
  return out;
}

String fmtPct(float v) {
  char buf[16];
  snprintf(buf, sizeof buf, "%+.2f %%", v);
  return String(buf);
}

bool timeIsValid() { return time(nullptr) > 1700000000; }

bool ensureWifi() {
  if (WiFi.status() == WL_CONNECTED) return true;
  Serial.printf("Verbinde mit WLAN \"%s\" ...\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  // Reduzierte Sendeleistung = kleinere Stromspitze (verhindert Brownout-Resets
  // bei schwachen USB-Netzteilen/Kabeln). Reicht fuer normale Wohnungen.
  WiFi.setTxPower(WIFI_TX_POWER);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setTxPower(WIFI_TX_POWER);
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) delay(500);
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("WLAN verbunden, IP %s\n", WiFi.localIP().toString().c_str());
    return true;
  }
  Serial.println("WLAN-Verbindung fehlgeschlagen");
  return false;
}

bool httpGetJson(const char* url, JsonDocument& doc) {
  WiFiClientSecure client;
  client.setInsecure();  // kein Zertifikats-Check (oeffentliche, nicht-sensitive Daten)
  HTTPClient http;
  http.useHTTP10(true);  // kein chunked encoding -> direkt aus dem Stream parsen
  http.setTimeout(15000);
  http.setUserAgent("Mozilla/5.0 (ESP32 eInk Dashboard)");
  if (!http.begin(client, url)) return false;
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.printf("HTTP %d fuer %s\n", code, url);
    http.end();
    return false;
  }
  DeserializationError err = deserializeJson(doc, http.getStream());
  http.end();
  if (err) {
    Serial.printf("JSON-Fehler (%s) fuer %s\n", err.c_str(), url);
    return false;
  }
  return true;
}

// ======================================================================
// Datenquellen
// ======================================================================

bool fetchWeather() {
  char url[400];
  snprintf(url, sizeof url,
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,weather_code"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
           "&timezone=auto&forecast_days=%d",
           LATITUDE, LONGITUDE, FORECAST_DAYS);
  JsonDocument doc;
  if (!httpGetJson(url, doc)) return false;
  JsonObject daily = doc["daily"];
  if (daily.isNull()) return false;

  weather.curTemp = doc["current"]["temperature_2m"] | NAN;
  weather.curCode = doc["current"]["weather_code"] | -1;
  for (int i = 0; i < FORECAST_DAYS; i++) {
    DayForecast& d = weather.days[i];
    strlcpy(d.date, daily["time"][i] | "", sizeof d.date);
    d.code = daily["weather_code"][i] | -1;
    d.tmax = daily["temperature_2m_max"][i] | NAN;
    d.tmin = daily["temperature_2m_min"][i] | NAN;
    d.rain = daily["precipitation_probability_max"][i] | -1;
  }
  weather.valid = true;
  Serial.printf("Wetter: %.1f C, Code %d\n", weather.curTemp, weather.curCode);
  return true;
}

bool fetchBitcoin() {
  JsonDocument doc;
  if (!httpGetJson("https://api.coingecko.com/api/v3/simple/price"
                   "?ids=bitcoin&vs_currencies=usd,chf&include_24hr_change=true",
                   doc))
    return false;
  float usd = doc["bitcoin"]["usd"] | NAN;
  if (isnan(usd)) return false;
  btc.usd = usd;
  btc.chf = doc["bitcoin"]["chf"] | NAN;
  btc.change24h = doc["bitcoin"]["usd_24h_change"] | NAN;
  btc.valid = true;
  Serial.printf("Bitcoin: %.0f USD\n", btc.usd);
  return true;
}

// Schlusskurs des letzten abgeschlossenen Handelstags (= "gestern Abend").
// symbol URL-kodiert, z.B. "%5EGSPC" (S&P 500) oder "GC%3DF" (Gold-Future).
bool fetchYahooClose(const char* symbol, const char* name, Quote& q) {
  char url[160];
  snprintf(url, sizeof url,
           "https://query1.finance.yahoo.com/v8/finance/chart/%s?range=5d&interval=1d", symbol);
  JsonDocument doc;
  if (!httpGetJson(url, doc)) return false;
  JsonObject r = doc["chart"]["result"][0];
  if (r.isNull()) return false;
  JsonArray ts = r["timestamp"];
  JsonArray cl = r["indicators"]["quote"][0]["close"];
  long regStart = r["meta"]["currentTradingPeriod"]["regular"]["start"] | 0L;
  long regEnd   = r["meta"]["currentTradingPeriod"]["regular"]["end"] | 0L;

  int n = min(ts.size(), cl.size());
  int idx[16];
  int k = 0;
  for (int i = 0; i < n && k < 16; i++)
    if (!cl[i].isNull()) idx[k++] = i;
  if (k < 2) return false;

  int last = k - 1;
  time_t now = time(nullptr);
  long lastTs = ts[idx[last]].as<long>();
  // Laeuft der Handel heute noch, ist der letzte Balken nicht abgeschlossen -> Vortag nehmen
  if (now >= regStart && now < regEnd && lastTs >= regStart) last--;
  if (last < 1) return false;

  float close = cl[idx[last]].as<float>();
  float prev  = cl[idx[last - 1]].as<float>();
  q.close = close;
  q.changePct = (close / prev - 1.0f) * 100.0f;
  q.closeTime = ts[idx[last]].as<long>();
  q.valid = true;
  Serial.printf("%s: %.2f (%+.2f%%)\n", name, q.close, q.changePct);
  return true;
}

bool fetchSp500() { return fetchYahooClose("%5EGSPC", "S&P 500", spx); }
// Gold-Future (COMEX), USD pro Feinunze. Handelstag 06:00-05:59 Schweizer Zeit.
bool fetchGold() { return fetchYahooClose("GC%3DF", "Gold", gold); }

bool isDue(const Source& s, time_t now) {
  if (now - s.lastTry < 60) return false;  // max. 1 Versuch pro Minute
  return s.lastOk == 0 || now - s.lastOk >= s.intervalMin * 60L;
}

void runIfDue(Source& s, bool (*fn)(), time_t now) {
  if (!isDue(s, now)) return;
  s.lastTry = now;
  if (fn()) s.lastOk = now;
}

void updateData(bool force = false) {
  if (!ensureWifi()) return;
  time_t now = time(nullptr);
  if (force) srcWeather.lastTry = srcBtc.lastTry = srcSpx.lastTry = srcGold.lastTry = 0;
  runIfDue(srcWeather, fetchWeather, now);
  runIfDue(srcBtc, fetchBitcoin, now);
  runIfDue(srcSpx, fetchSp500, now);
  runIfDue(srcGold, fetchGold, now);
}

// ======================================================================
// Zeichnen
// ======================================================================

// align: 0 = links, 1 = zentriert, 2 = rechts; y = Grundlinie
void text(int x, int y, const char* s, const uint8_t* font, int align = 0,
          uint16_t color = GxEPD_BLACK) {
  u8g2.setFont(font);
  u8g2.setForegroundColor(color);
  int w = u8g2.getUTF8Width(s);
  if (align == 1) x -= w / 2;
  else if (align == 2) x -= w;
  u8g2.drawUTF8(x, y, s);
  u8g2.setForegroundColor(GxEPD_BLACK);
}
void text(int x, int y, const String& s, const uint8_t* font, int align = 0,
          uint16_t color = GxEPD_BLACK) {
  text(x, y, s.c_str(), font, align, color);
}

void thickLine(int x0, int y0, int x1, int y1, int w) {
  for (int dx = -w / 2; dx <= w / 2; dx++)
    for (int dy = -w / 2; dy <= w / 2; dy++)
      display.drawLine(x0 + dx, y0 + dy, x1 + dx, y1 + dy, GxEPD_BLACK);
}

void drawSun(int cx, int cy, int r) {
  display.fillCircle(cx, cy, r, GxEPD_BLACK);
  for (int i = 0; i < 8; i++) {
    float a = i * PI / 4;
    int r0 = r + r / 2, r1 = r + r + r / 3;
    thickLine(cx + cos(a) * r0, cy + sin(a) * r0, cx + cos(a) * r1, cy + sin(a) * r1, 3);
  }
}

// Wolke der Breite s; reicht von cy-0.4s bis cy+0.2s
void cloudShape(int cx, int cy, int s, int in, uint16_t c) {
  int bottom = cy + s / 5;
  int r1 = s * 0.20, r2 = s * 0.27, r3 = s * 0.19;
  display.fillCircle(cx - s * 0.28, bottom - r1, r1 - in, c);
  display.fillCircle(cx - s * 0.02, bottom - r2 - s * 0.06, r2 - in, c);
  display.fillCircle(cx + s * 0.29, bottom - r3, r3 - in, c);
  int x0 = cx - s * 0.28, x1 = cx + s * 0.29;
  display.fillRect(x0, bottom - s * 0.2 + in, x1 - x0, s * 0.2 - 2 * in, c);
}

void drawCloud(int cx, int cy, int s) {
  cloudShape(cx, cy, s, 0, GxEPD_BLACK);
  cloudShape(cx, cy, s, 4, GxEPD_WHITE);
}

// WMO-Wettercode -> Icon, zentriert in (cx, cy), Groesse s
void drawWeatherIcon(int cx, int cy, int s, int code) {
  if (code == 0) {
    drawSun(cx, cy, s * 0.2);
  } else if (code == 1 || code == 2) {
    drawSun(cx + s * 0.15, cy - s * 0.12, s * 0.14);
    drawCloud(cx - s * 0.06, cy + s * 0.14, s * 0.75);
  } else if (code == 3) {
    drawCloud(cx, cy + s * 0.1, s * 0.95);
  } else if (code == 45 || code == 48) {
    drawCloud(cx, cy - s * 0.02, s * 0.8);
    for (int i = 0; i < 3; i++) {
      int y = cy + s * 0.25 + i * s * 0.09;
      thickLine(cx - s * 0.38 + (i % 2) * 8, y, cx + s * 0.38 - (i % 2) * 8, y, 3);
    }
  } else {
    // Niederschlag: Wolke oben, darunter Regen/Schnee/Blitz
    int ccy = cy - s * 0.05;
    drawCloud(cx, ccy, s * 0.85);
    int top = ccy + s * 0.85 * 0.2 + 8;
    bool snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
    bool thunder = code >= 95;
    if (thunder) {
      int x = cx, y = top - 4;
      display.fillTriangle(x + 6, y, x - 12, y + s * 0.2, x + 2, y + s * 0.2, GxEPD_BLACK);
      display.fillTriangle(x - 2, y + s * 0.16, x + 14, y + s * 0.16, x - 8, y + s * 0.38, GxEPD_BLACK);
    } else if (snow) {
      for (int i = 0; i < 3; i++) {
        int x = cx + (i - 1) * s * 0.25, y = top + (i % 2) * s * 0.12 + 8;
        int r = s * 0.06;
        thickLine(x - r, y, x + r, y, 2);
        thickLine(x - r / 2, y - r, x + r / 2, y + r, 2);
        thickLine(x - r / 2, y + r, x + r / 2, y - r, 2);
      }
    } else {
      int drops = (code == 51 || code == 53 || code == 56 || code == 61 || code == 80) ? 3 : 4;
      for (int i = 0; i < drops; i++) {
        int x = cx + (i - (drops - 1) / 2.0f) * s * 0.18;
        thickLine(x + 4, top, x - 4, top + s * 0.18, 3);
      }
    }
  }
}

const char* weatherText(int c) {
  if (c == 0) return "Klar";
  if (c == 1 || c == 2) return "Leicht bewölkt";
  if (c == 3) return "Bedeckt";
  if (c == 45 || c == 48) return "Nebel";
  if (c >= 51 && c <= 57) return "Nieselregen";
  if (c >= 61 && c <= 67) return "Regen";
  if (c >= 71 && c <= 77) return "Schnee";
  if (c >= 80 && c <= 82) return "Regenschauer";
  if (c == 85 || c == 86) return "Schneeschauer";
  if (c >= 95) return "Gewitter";
  return "-";
}

void dateString(const struct tm& t, char* out, size_t len) {
  snprintf(out, len, "%04d-%02d-%02d", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
}

void drawClockAndDate(const struct tm& t) {
  char buf[64];
  if (!timeIsValid()) {
    text(24, 122, "--:--", u8g2_font_logisoso92_tn);
    text(26, 178, "Warte auf Zeit / WLAN ...", u8g2_font_helvB24_tf);
    return;
  }
  strftime(buf, sizeof buf, "%H:%M", &t);
  text(24, 122, buf, u8g2_font_logisoso92_tn);
  snprintf(buf, sizeof buf, "%s, %d. %s %d", WEEKDAYS_LONG[t.tm_wday], t.tm_mday, MONTHS[t.tm_mon],
           t.tm_year + 1900);
  u8g2.setFont(u8g2_font_helvB24_tf);
  text(26, 178, buf, u8g2.getUTF8Width(buf) <= 500 ? u8g2_font_helvB24_tf : u8g2_font_helvB18_tf);

  if (weather.valid) {
    snprintf(buf, sizeof buf, "%s  ·  %.1f °C  ·  %s", LOCATION_NAME, weather.curTemp,
             weatherText(weather.curCode));
    text(26, 220, buf, u8g2_font_helvR18_tf);
  }
}

// Ein Kurs-Block (76 px hoch): rote Ueberschrift, grosser Wert, kleine Zusatzzeile
static const int MKT_X = 574;

void drawQuoteBlock(int y0, const char* title, const Quote& q, const char* prefix) {
  text(MKT_X, y0 + 20, title, u8g2_font_helvB14_tf, 0, ACCENT);
  if (!q.valid) {
    text(MKT_X, y0 + 50, "keine Daten", u8g2_font_helvR18_tf);
    return;
  }
  text(MKT_X, y0 + 50, String(prefix) + fmtNum(q.close, 2), u8g2_font_helvB24_tf);
  struct tm ct;
  localtime_r(&q.closeTime, &ct);
  char buf[64];
  snprintf(buf, sizeof buf, "%s   Schluss %s %d.%d.", fmtPct(q.changePct).c_str(),
           WEEKDAYS_SHORT[ct.tm_wday], ct.tm_mday, ct.tm_mon + 1);
  text(MKT_X, y0 + 72, buf, u8g2_font_helvR14_tf);
}

void drawMarkets() {
  int y0 = 6;
  text(MKT_X, y0 + 20, "Bitcoin", u8g2_font_helvB14_tf, 0, ACCENT);
  if (btc.valid) {
    text(MKT_X, y0 + 50, "$ " + fmtNum(btc.usd, 0), u8g2_font_helvB24_tf);
    String sub = "CHF " + fmtNum(btc.chf, 0);
    if (!isnan(btc.change24h)) sub += "   " + fmtPct(btc.change24h) + " (24h)";
    text(MKT_X, y0 + 72, sub, u8g2_font_helvR14_tf);
  } else {
    text(MKT_X, y0 + 50, "keine Daten", u8g2_font_helvR18_tf);
  }

  drawQuoteBlock(82, "S&P 500", spx, "");
  drawQuoteBlock(158, "Gold (Unze)", gold, "$ ");
}

void drawForecast(const struct tm& t) {
  const int top = 244, colW = 176;
  display.fillRect(12, top, 856, 3, ACCENT);
  if (!weather.valid) {
    text(440, 390, "Wetterdaten werden geladen ...", u8g2_font_helvR18_tf, 1);
    return;
  }

  char today[11], tomorrow[11];
  dateString(t, today, sizeof today);
  struct tm tm2 = t;
  tm2.tm_mday += 1;
  tm2.tm_hour = 12;
  mktime(&tm2);
  dateString(tm2, tomorrow, sizeof tomorrow);

  // ersten Tag >= heute suchen
  int start = 0;
  while (start < FORECAST_DAYS - 1 && strcmp(weather.days[start].date, today) < 0) start++;

  char buf[48];
  for (int col = 0; col < 5 && start + col < FORECAST_DAYS; col++) {
    const DayForecast& d = weather.days[start + col];
    int cx = col * colW + colW / 2;
    if (col > 0) display.drawFastVLine(col * colW, top + 18, 250, ACCENT);

    int y, m, dd;
    if (strcmp(d.date, today) == 0) {
      strlcpy(buf, "Heute", sizeof buf);
    } else if (strcmp(d.date, tomorrow) == 0) {
      strlcpy(buf, "Morgen", sizeof buf);
    } else if (sscanf(d.date, "%d-%d-%d", &y, &m, &dd) == 3) {
      struct tm dt = {};
      dt.tm_year = y - 1900;
      dt.tm_mon = m - 1;
      dt.tm_mday = dd;
      dt.tm_hour = 12;
      mktime(&dt);
      snprintf(buf, sizeof buf, "%s %d.%d.", WEEKDAYS_SHORT[dt.tm_wday], dd, m);
    } else {
      buf[0] = 0;
    }
    text(cx, top + 40, buf, u8g2_font_helvB18_tf, 1, ACCENT);

    drawWeatherIcon(cx, top + 110, 100, d.code);
    text(cx, top + 188, weatherText(d.code), u8g2_font_helvR12_tf, 1);

    snprintf(buf, sizeof buf, "%.0f° / %.0f°", d.tmax, d.tmin);
    text(cx, top + 224, buf, u8g2_font_helvB18_tf, 1);
    if (d.rain >= 0) {
      snprintf(buf, sizeof buf, "Regen %d %%", d.rain);
      text(cx, top + 252, buf, u8g2_font_helvR12_tf, 1);
    }
  }
}

void drawStatus() {
  char buf[48];
  if (WiFi.status() != WL_CONNECTED) {
    strlcpy(buf, "WLAN getrennt", sizeof buf);
  } else {
    time_t newest = max(max(srcWeather.lastOk, srcBtc.lastOk), max(srcSpx.lastOk, srcGold.lastOk));
    if (newest == 0) return;
    struct tm lt;
    localtime_r(&newest, &lt);
    strftime(buf, sizeof buf, "Daten %H:%M", &lt);
  }
  text(874, 524, buf, u8g2_font_helvR08_tf, 2);
}

// 3-Farben-Displays koennen keinen schnellen Teil-Refresh -> immer voller Refresh (~15-20 s)
void drawScreen(const struct tm& t) {
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    drawClockAndDate(t);
    display.fillRect(548, 22, 2, 205, ACCENT);
    drawMarkets();
    drawForecast(t);
    drawStatus();
  } while (display.nextPage());
  display.powerOff();
}

// ======================================================================
// Setup / Loop
// ======================================================================

int lastDrawnMinute = -1;
bool drewWithValidTime = false;

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nE-Ink Dashboard startet");

  // Waveshare-Board hat nicht-standardmaessige SPI-Pins -> HSPI umlegen
  hspi.begin(PIN_SCK, 12, PIN_MOSI, PIN_CS);
  display.epd2.selectSPI(hspi, SPISettings(4000000, MSBFIRST, SPI_MODE0));
  display.init(115200, true, 2, false);
  display.setRotation(0);

  u8g2.begin(display);
  u8g2.setFontMode(1);
  u8g2.setForegroundColor(GxEPD_BLACK);
  u8g2.setBackgroundColor(GxEPD_WHITE);

  configTzTime(TZ_INFO, NTP_SERVER1, NTP_SERVER2);
  if (ensureWifi()) {
    for (int i = 0; i < 40 && !timeIsValid(); i++) delay(250);
    updateData(true);
  }
}

void loop() {
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);

  // Neu zeichnen: beim Start, sobald die Zeit erstmals bekannt ist, und dann
  // alle DISPLAY_INTERVAL_MIN Minuten (zur vollen 5-Minuten-Marke)
  bool first = lastDrawnMinute < 0 || (!drewWithValidTime && timeIsValid());
  bool due = t.tm_min != lastDrawnMinute && t.tm_min % DISPLAY_INTERVAL_MIN == 0;
  if (first || due) {
    drawScreen(t);
    lastDrawnMinute = t.tm_min;
    drewWithValidTime = timeIsValid();
  }

  // Daten zwischen den Display-Updates holen
  if (t.tm_sec >= 20 && t.tm_sec < 50) updateData();

  delay(500);
}
