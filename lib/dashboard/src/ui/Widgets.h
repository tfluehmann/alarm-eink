#pragma once
// Die einzelnen Bildschirmbereiche des Dashboards.

#include "core/Models.h"
#include "core/StatusSources.h"
#include "ui/Widget.h"

namespace dash {

// Gefuelltes Rechteck, z.B. rote Trennlinie
class RectWidget : public IWidget {
 public:
  RectWidget(int x, int y, int w, int h, Color color) : x_(x), y_(y), w_(w), h_(h), color_(color) {}
  void draw(ICanvas& canvas, const RenderContext& ctx) const override;

 private:
  int x_, y_, w_, h_;
  Color color_;
};

// Grosse Uhrzeit, deutsches Datum und aktuelles Wetter
class ClockWidget : public IWidget {
 public:
  ClockWidget(const WeatherData& weather, const char* locationName)
      : weather_(weather), location_(locationName) {}
  void draw(ICanvas& canvas, const RenderContext& ctx) const override;

 private:
  const WeatherData& weather_;
  const char* location_;
};

// Kurs-Block (76 px hoch): rote Ueberschrift, grosser Wert, kleine Zusatzzeile
class BitcoinWidget : public IWidget {
 public:
  BitcoinWidget(const BitcoinData& data, int y0) : data_(data), y0_(y0) {}
  void draw(ICanvas& canvas, const RenderContext& ctx) const override;

 private:
  const BitcoinData& data_;
  int y0_;
};

class QuoteWidget : public IWidget {
 public:
  // prefix z.B. "$ " vor dem Kurs
  QuoteWidget(const QuoteData& data, int y0, const char* title, const char* prefix)
      : data_(data), y0_(y0), title_(title), prefix_(prefix) {}
  void draw(ICanvas& canvas, const RenderContext& ctx) const override;

 private:
  const QuoteData& data_;
  int y0_;
  const char* title_;
  const char* prefix_;
};

// 5-Tage-Prognose mit Icons
class ForecastWidget : public IWidget {
 public:
  explicit ForecastWidget(const WeatherData& weather) : weather_(weather) {}
  void draw(ICanvas& canvas, const RenderContext& ctx) const override;

 private:
  const WeatherData& weather_;
};

// Statuszeile unten rechts: "WLAN getrennt" oder "Daten HH:MM"
class StatusWidget : public IWidget {
 public:
  StatusWidget(const INetworkStatus& network, const IDataFreshness& freshness)
      : network_(network), freshness_(freshness) {}
  void draw(ICanvas& canvas, const RenderContext& ctx) const override;

 private:
  const INetworkStatus& network_;
  const IDataFreshness& freshness_;
};

}  // namespace dash
