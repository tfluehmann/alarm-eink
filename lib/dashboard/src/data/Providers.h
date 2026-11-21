#pragma once
// Konkrete Datenquellen. Jede kennt ihre URL und ihren Parser und haelt ihre Daten.

#include <cstddef>

#include "core/Models.h"
#include "data/IDataProvider.h"
#include "data/IHttpClient.h"
#include "data/ILogger.h"

namespace dash {

class WeatherProvider : public IDataProvider {
 public:
  WeatherProvider(IHttpClient& http, ILogger& log, double latitude, double longitude,
                  int intervalMin);
  const char* name() const override { return "Wetter"; }
  int intervalMinutes() const override { return intervalMin_; }
  bool fetch(time_t now) override;
  const WeatherData& data() const { return data_; }
  void buildUrl(char* out, size_t len) const;

 private:
  IHttpClient& http_;
  ILogger& log_;
  double latitude_, longitude_;
  int intervalMin_;
  WeatherData data_;
};

class BitcoinProvider : public IDataProvider {
 public:
  BitcoinProvider(IHttpClient& http, ILogger& log, int intervalMin);
  const char* name() const override { return "Bitcoin"; }
  int intervalMinutes() const override { return intervalMin_; }
  bool fetch(time_t now) override;
  const BitcoinData& data() const { return data_; }
  static const char* url();

 private:
  IHttpClient& http_;
  ILogger& log_;
  int intervalMin_;
  BitcoinData data_;
};

// Tages-Schlusskurs eines Yahoo-Finance-Symbols. Weitere Kurse = weitere Instanz.
class YahooQuoteProvider : public IDataProvider {
 public:
  // symbol URL-kodiert, z.B. "%5EGSPC" (S&P 500) oder "GC%3DF" (Gold-Future)
  YahooQuoteProvider(IHttpClient& http, ILogger& log, const char* symbol, const char* name,
                     int intervalMin);
  const char* name() const override { return name_; }
  int intervalMinutes() const override { return intervalMin_; }
  bool fetch(time_t now) override;
  const QuoteData& data() const { return data_; }
  void buildUrl(char* out, size_t len) const;

 private:
  IHttpClient& http_;
  ILogger& log_;
  const char* symbol_;
  const char* name_;
  int intervalMin_;
  QuoteData data_;
};

// Pollenflug (Open-Meteo Air Quality), Tagesmaximum fuer heute
class PollenProvider : public IDataProvider {
 public:
  PollenProvider(IHttpClient& http, ILogger& log, double latitude, double longitude,
                 int intervalMin);
  const char* name() const override { return "Pollen"; }
  int intervalMinutes() const override { return intervalMin_; }
  bool fetch(time_t now) override;
  const PollenData& data() const { return data_; }
  void buildUrl(char* out, size_t len) const;

 private:
  IHttpClient& http_;
  ILogger& log_;
  double latitude_, longitude_;
  int intervalMin_;
  PollenData data_;
};

// Naechste Abfahrten einer Haltestelle (transport.opendata.ch)
class TransitProvider : public IDataProvider {
 public:
  // stationId: Haltestellen-Nummer (z.B. "8589048" = Zollikofen, Geisshubel)
  // via: Richtungsfilter (Ziel oder Haltestelle unterwegs enthaelt via), nullptr/"" = alle
  TransitProvider(IHttpClient& http, ILogger& log, const char* stationId, int intervalMin,
                  const char* via = nullptr);
  const char* name() const override { return "OeV"; }
  int intervalMinutes() const override { return intervalMin_; }
  bool fetch(time_t now) override;
  const TransitData& data() const { return data_; }
  void buildUrl(char* out, size_t len) const;

 private:
  IHttpClient& http_;
  ILogger& log_;
  const char* stationId_;
  int intervalMin_;
  const char* via_;
  TransitData data_;
};

}  // namespace dash
