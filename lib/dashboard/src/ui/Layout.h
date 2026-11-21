#pragma once
// Bildschirm-Layout fuer 880x528 Pixel.

namespace dash {
namespace layout {

constexpr int kWidth = 880;
constexpr int kHeight = 528;

// Linke Spalte: Uhrzeit, Datum, aktuelles Wetter
constexpr int kClockX = 24;
constexpr int kClockBaseline = 122;
constexpr int kDateX = 26;
constexpr int kDateBaseline = 178;
constexpr int kDateMaxWidth = 500;  // breiter -> kleinere Schrift
constexpr int kCurrentWeatherBaseline = 220;

// Senkrechte Trennlinie zwischen Uhr und Kursen
constexpr int kDividerX = 548, kDividerY = 22, kDividerW = 2, kDividerH = 205;

// Rechts neben der Uhr (endet bei x=288): Sonne, UV-Index, Pollen
constexpr int kOutdoorLabelX = 312;
constexpr int kOutdoorValueX = 380;
constexpr int kOutdoorValueMaxWidth = 158;  // bis 10 px vor der Trennlinie
constexpr int kOutdoorFirstBaseline = 50;
constexpr int kOutdoorLineHeight = 34;

// Rechte Spalte: Kurs-Bloecke (je 56 px hoch): Titel links + Kurs rechts, darunter Zusatzzeile
constexpr int kMarketX = 574;
constexpr int kMarketRight = 870;
constexpr int kMarketBlockHeight = 56;
constexpr int kMarketFirstY = 6;
constexpr int kMarketBlocks = 3;
// Oberkante des Kurs-Blocks index (0 = oben). Ein vierter Block braucht Layout-Aenderungen.
constexpr int marketBlockY(int index) { return kMarketFirstY + index * kMarketBlockHeight; }

// Rechte Spalte unter den Kursen: naechste OeV-Abfahrten
constexpr int kTransitX = 574;
constexpr int kTransitDestX = 612;
constexpr int kTransitRight = 870;
constexpr int kTransitFirstBaseline = 196;
constexpr int kTransitLineHeight = 28;
constexpr int kTransitRows = 2;

// Prognose unten
constexpr int kForecastTop = 244;
constexpr int kForecastColumnWidth = 176;
constexpr int kForecastColumns = 5;

// Statuszeile unten rechts
constexpr int kStatusX = 874, kStatusBaseline = 524;

}  // namespace layout
}  // namespace dash
