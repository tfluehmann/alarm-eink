#pragma once
// Test-Doubles fuer die Interfaces der Dashboard-Bibliothek.

#include <ArduinoJson.h>

#include <cstring>
#include <ctime>
#include <functional>
#include <string>
#include <vector>

#include "core/IClock.h"
#include "core/ISleeper.h"
#include "core/StatusSources.h"
#include "data/IDataProvider.h"
#include "data/IFetcher.h"
#include "data/IHttpClient.h"
#include "data/ILogger.h"
#include "data/INetwork.h"
#include "ui/IDisplay.h"

namespace fake {

// Feste Zeit; Lokalzeit = UTC + Offset (Standard: MEZ = UTC+1, keine Sommerzeit)
class Clock : public dash::IClock {
 public:
  explicit Clock(time_t now = 0, long utcOffsetSec = 3600) : now_(now), offset_(utcOffsetSec) {}
  time_t now() const override { return now_; }
  struct tm toLocal(time_t t) const override {
    const time_t shifted = t + offset_;
    struct tm out;
    gmtime_r(&shifted, &out);
    return out;
  }
  void set(time_t t) { now_ = t; }
  void advance(time_t sec) { now_ += sec; }

 private:
  time_t now_;
  long offset_;
};

// Antwortet je nach URL-Teilstring mit HTTP-Status + Body.
class HttpClient : public dash::IHttpClient {
 public:
  struct Route {
    std::string urlPart;
    int status;
    std::string body;
  };

  void respond(const std::string& urlPart, int status, const std::string& body) {
    for (auto& r : routes_)
      if (r.urlPart == urlPart) {
        r.status = status;
        r.body = body;
        return;
      }
    routes_.push_back({urlPart, status, body});
  }

  // Wendet den Filter wie das Geraet an, damit Tests fehlende Filterfelder bemerken.
  bool getJson(const char* url, JsonDocument& doc, const JsonDocument* filter) override {
    requests.emplace_back(url);
    usedFilter.push_back(filter != nullptr);
    for (const auto& r : routes_) {
      if (strstr(url, r.urlPart.c_str()) == nullptr) continue;
      if (r.status != 200) return false;
      if (filter) return !deserializeJson(doc, r.body, DeserializationOption::Filter(*filter));
      return !deserializeJson(doc, r.body);
    }
    return false;  // keine Verbindung
  }

  std::vector<std::string> requests;
  std::vector<bool> usedFilter;

 private:
  std::vector<Route> routes_;
};

class Network : public dash::INetwork {
 public:
  bool ensureConnected() override {
    ensureCalls++;
    return connected;
  }
  bool isConnected() const override { return connected; }
  bool connected = true;
  int ensureCalls = 0;
};

class Logger : public dash::ILogger {
 public:
  void write(const char* line) override { lines.emplace_back(line); }
  std::vector<std::string> lines;
};

// Datenquelle mit vorgegebenem Ergebnis; zeichnet Aufrufe auf.
class Provider : public dash::IDataProvider {
 public:
  Provider(const char* name, int intervalMin, std::vector<std::string>* callLog = nullptr)
      : name_(name), interval_(intervalMin), log_(callLog) {}
  const char* name() const override { return name_; }
  int intervalMinutes() const override { return interval_; }
  bool fetch(time_t now) override {
    calls++;
    lastNow = now;
    if (log_) log_->push_back(name_);
    return succeed;
  }
  bool succeed = true;
  int calls = 0;
  time_t lastNow = 0;

 private:
  const char* name_;
  int interval_;
  std::vector<std::string>* log_;
};

class Freshness : public dash::IDataFreshness {
 public:
  time_t newestSuccess() const override { return newest; }
  time_t newest = 0;
};

// Zeichnet update()-Aufrufe auf (true = force).
class Fetcher : public dash::IFetcher {
 public:
  void update(bool force) override { calls.push_back(force); }
  std::vector<bool> calls;
};

// Zeichnet show()-Aufrufe auf; onShow simuliert z.B. Zeit, die waehrend des Refreshs vergeht.
class Display : public dash::IDisplay {
 public:
  struct Shown {
    struct tm local;
    bool timeValid;
  };
  void show(const dash::Screen&, const dash::RenderContext& ctx) override {
    shown.push_back({ctx.local, ctx.timeValid});
    if (onShow) onShow();
  }
  std::vector<Shown> shown;
  std::function<void()> onShow;
};

// Stellt beim Warten die Fake-Uhr weiter; onSleep z.B. fuer "NTP synchronisiert jetzt".
class Sleeper : public dash::ISleeper {
 public:
  explicit Sleeper(Clock& clock) : clock_(clock) {}
  void sleepMs(unsigned long ms) override {
    totalMs += ms;
    clock_.advance(static_cast<time_t>(ms / 1000));
    if (onSleep) onSleep();
  }
  unsigned long totalMs = 0;
  std::function<void()> onSleep;

 private:
  Clock& clock_;
};

}  // namespace fake
