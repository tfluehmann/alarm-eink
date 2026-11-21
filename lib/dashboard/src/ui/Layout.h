#pragma once
// Bildschirm-Layout fuer 880x528 Pixel.

namespace dash {
namespace layout {

constexpr int kWidth = 880;
constexpr int kHeight = 528;

// Linke Spalte: Uhrzeit, darunter kurzes Datum (links) und OeV (rechts), dann aktuelles Wetter
constexpr int kClockX = 24;
constexpr int kClockBaseline = 122;
constexpr int kDateX = 26;
constexpr int kDateBaseline = 176;  // mittig zwischen den zwei OeV-Zeilen
constexpr int kCurrentWeatherBaseline = 220;

// Senkrechte Trennlinie zwischen Uhr und Kursen
constexpr int kDividerX = 548, kDividerY = 22, kDividerW = 2, kDividerH = 205;

// Rechts neben der Uhr (endet bei x=288): Sonne, UV-Index, Pollen
constexpr int kOutdoorLabelX = 312;
constexpr int kOutdoorValueX = 380;
constexpr int kOutdoorValueMaxWidth = 158;  // bis 10 px vor der Trennlinie
constexpr int kOutdoorFirstBaseline = 50;
constexpr int kOutdoorLineHeight = 34;

// Rechte Spalte: Kurs-Bloecke (Inhalt 56 px: Titel links + Kurs rechts, darunter
// Zusatzzeile), im Abstand von 76 px gleichmaessig neben der Trennlinie verteilt
constexpr int kMarketX = 574;
constexpr int kMarketRight = 870;
constexpr int kMarketBlockHeight = 76;
constexpr int kMarketFirstY = 6;
constexpr int kMarketBlocks = 3;
// Oberkante des Kurs-Blocks index (0 = oben). Ein vierter Block braucht Layout-Aenderungen.
constexpr int marketBlockY(int index) { return kMarketFirstY + index * kMarketBlockHeight; }

// Neben dem Datum (endet bei ~x=190): naechste OeV-Abfahrten, bis 10 px vor der Trennlinie
constexpr int kTransitX = 214;
constexpr int kTransitDestX = 252;
constexpr int kTransitRight = 538;
constexpr int kTransitFirstBaseline = 162;
constexpr int kTransitLineHeight = 26;
constexpr int kTransitRows = 2;

// Prognose unten
constexpr int kForecastTop = 244;
constexpr int kForecastColumnWidth = 176;
constexpr int kForecastColumns = 5;

// Statuszeile unten rechts
constexpr int kStatusX = 874, kStatusBaseline = 524;

}  // namespace layout
}  // namespace dash
