#pragma once
// Auswahl und Beschriftung von OeV-Abfahrten.

#include <ctime>
#include <string>

#include "core/Models.h"

namespace dash {

// Tatsaechliche Abfahrt (Plan + Verspaetung)
time_t effectiveDeparture(const Departure& d);

// Schreibt die Indizes der naechsten (hoechstens maxCount) Abfahrten nach outIdx, die
// fruehestens in leadMinutes Minuten abfahren (Fussweg zur Haltestelle). Rueckgabe: Anzahl.
int selectUpcoming(const TransitData& data, time_t now, int leadMinutes, int maxCount,
                   int* outIdx);

// Liniennummer fuer die Anzeige: Bus/Tram nur die Nummer ("34"), sonst mit Kategorie ("S7").
std::string lineLabel(const Departure& d);

// Entfernt ein fuehrendes Praefix, z.B. "Zollikofen, Hirzenfeld" -> "Hirzenfeld".
const char* stripPrefix(const char* text, const char* prefix);

// Teil vor dem ersten ", " ("Unterzollikofen, Bahnhof" -> "Unterzollikofen"), sonst text.
std::string beforeComma(const char* text);

}  // namespace dash
