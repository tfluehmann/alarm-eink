#pragma once
#include "ui/ICanvas.h"

namespace dash {

void drawThickLine(ICanvas& c, int x0, int y0, int x1, int y1, int w);
void drawSun(ICanvas& c, int cx, int cy, int r);
// Wolke der Breite s; reicht von cy-0.4s bis cy+0.2s
void drawCloud(ICanvas& c, int cx, int cy, int s);
// WMO-Wettercode -> Icon, zentriert in (cx, cy), Groesse s
void drawWeatherIcon(ICanvas& c, int cx, int cy, int s, int code);

}  // namespace dash
