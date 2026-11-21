#pragma once
#include <ctime>

#include "core/IClock.h"
#include "ui/ICanvas.h"

namespace dash {

// Alles, was ein Widget zum Zeichnen ueber "jetzt" wissen muss.
struct RenderContext {
  struct tm local;         // aktuelle Lokalzeit
  bool timeValid;          // Zeit per NTP gesetzt?
  const IClock& clock;     // fuer Umrechnung weiterer Zeitstempel in Lokalzeit
  time_t now = 0;          // Zeitpunkt, zu dem local bestimmt wurde (gleich fuer alle Seiten)
};

// Ein Bildschirmbereich. Neue Inhalte = neues Widget, bestehende bleiben unveraendert.
class IWidget {
 public:
  virtual ~IWidget() = default;
  virtual void draw(ICanvas& canvas, const RenderContext& ctx) const = 0;
};

}  // namespace dash
