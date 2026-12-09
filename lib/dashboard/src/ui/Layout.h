#pragma once
// Bildschirm-Layout fuer 880x528 Pixel.

namespace dash {
namespace layout {

constexpr int kWidth = 880;
constexpr int kHeight = 528;

// Senkrechte Trennlinie zwischen Uhr und Kursen
constexpr int kDividerX = 548, kDividerY = 22, kDividerW = 2, kDividerH = 205;

// Linke Spalte: Uhrzeit, darunter kurzes Datum (links) und OeV (rechts), dann aktuelles Wetter
constexpr int kClockX = 24;
constexpr int kClockBaseline = 122;
constexpr int kDateX = 26;
constexpr int kDateBaseline = 176;  // HelvB24, optisch mittig zwischen den zwei OeV-Zeilen
constexpr int kCurrentWeatherBaseline = 220;

// Rechts neben der Uhr (endet bei x=288): Sonne, UV-Index, Pollen
constexpr int kOutdoorLabelX = 312;
constexpr int kOutdoorValueX = 380;
constexpr int kOutdoorValueMaxWidth = 158;  // bis 10 px vor der Trennlinie
constexpr int kOutdoorFirstBaseline = 50;
constexpr int kOutdoorLineHeight = 34;

// Unter Sonne/UV/Pollen: naechste OeV-Abfahrten. Linie unter den Bezeichnungen, Ziel
// dahinter, Abfahrtszeit direkt nach dem Ziel; alles bis 10 px vor der Trennlinie.
constexpr int kTransitX = kOutdoorLabelX;
constexpr int kTransitDestX = kTransitX + 36;  // Platz fuer Linie "S12" (32 px)
constexpr int kTransitRight = 538;
constexpr int kTransitGap = 8;  // zwischen Ziel und Abfahrtszeit
constexpr int kTransitFirstBaseline = 154;
constexpr int kTransitLineHeight = 26;
constexpr int kTransitRows = 2;

// Unter den OeV-Zeilen im gleichen Raster: Raumsensor (CO2 + Bewertung, darunter T / Feuchte)
constexpr int kIndoorFirstBaseline = kTransitFirstBaseline + kTransitRows * kTransitLineHeight;
constexpr int kIndoorLineHeight = kTransitLineHeight;

// Wetterzeile links darf nicht in die Spalte Sonne/UV/Pollen/OeV/Raum laufen
constexpr int kCurrentWeatherMaxWidth = kOutdoorLabelX - 10 - kDateX;

// Rechte Spalte: Kurs-Bloecke (Inhalt 56 px: Titel links + Kurs rechts, darunter
// Zusatzzeile), im Abstand von 76 px gleichmaessig neben der Trennlinie verteilt
constexpr int kMarketX = 574;
constexpr int kMarketRight = 870;
constexpr int kMarketBlockHeight = 76;
constexpr int kMarketFirstY = 6;
constexpr int kMarketBlocks = 3;
// Oberkante des Kurs-Blocks index (0 = oben). Ein vierter Block braucht Layout-Aenderungen.
constexpr int marketBlockY(int index) { return kMarketFirstY + index * kMarketBlockHeight; }


// Prognose unten
constexpr int kForecastTop = 244;
constexpr int kForecastColumnWidth = 176;
constexpr int kForecastColumns = 5;

// Statuszeile unten rechts
constexpr int kStatusX = 874, kStatusBaseline = 524;

}  // namespace layout
}  // namespace dash
