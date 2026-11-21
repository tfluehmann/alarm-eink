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

// Rechte Spalte: Kurs-Bloecke (je 76 px hoch)
constexpr int kMarketX = 574;
constexpr int kMarketBlockHeight = 76;
constexpr int kMarketFirstY = 6;
constexpr int kMarketBlocks = 3;  // passt zur Hoehe der Trennlinie (kDividerH)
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
