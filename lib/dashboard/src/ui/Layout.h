#pragma once
// Bildschirm-Layout fuer 880x528 Pixel.

namespace dash {
namespace layout {

constexpr int kWidth = 880;
constexpr int kHeight = 528;

// Senkrechte Trennlinie zwischen Uhr und Kursen
constexpr int kDividerX = 548, kDividerY = 22, kDividerW = 2, kDividerH = 205;

// Linke Spalte (x 12..276): Uhrzeit oben links, darunter Datum, aktuelles Wetter, OeV
constexpr int kClockX = 12;
constexpr int kClockBaseline = 104;  // Ziffern 92 px hoch -> 12 px Rand oben
constexpr int kDateX = 14;
constexpr int kDateBaseline = 140;   // HelvB24
constexpr int kCurrentWeatherBaseline = 168;  // HelvB18 (zu breit -> HelvB14, ohne Ort)
constexpr int kLeftColumnRight = 276;  // Uhr "00:00" endet bei 12 + 264
constexpr int kCurrentWeatherMaxWidth = kLeftColumnRight - kDateX;

// Naechste OeV-Abfahrten unter dem Wetter: Linie, Ziel, direkt dahinter die Abfahrtszeit
constexpr int kTransitX = kDateX;
constexpr int kTransitDestX = kTransitX + 36;  // Platz fuer Linie "S12" (32 px)
constexpr int kTransitRight = kLeftColumnRight;
constexpr int kTransitGap = 8;  // zwischen Ziel und Abfahrtszeit
constexpr int kTransitFirstBaseline = 198;
constexpr int kTransitLineHeight = 26;
constexpr int kTransitRows = 2;

// Mittlere Spalte (x 300..538, bis 10 px vor der Trennlinie): rote Bezeichnungen links,
// Werte in einer gemeinsamen Spalte (breiteste Bezeichnung "Feuchte" = 72 px + Abstand)
constexpr int kMidX = 300;
constexpr int kMidRight = 538;
constexpr int kMidValueX = kMidX + 84;

// Raumklima oben: "CO2", darunter der Wert in grossen Ziffern mit "ppm" und Bewertung
// daneben; dann "Temp." und "Feuchte"
constexpr int kIndoorLabelBaseline = 30;
constexpr int kIndoorCo2Baseline = 80;    // Logisoso 42 px -> Oberkante 38
constexpr int kIndoorUnitBaseline = 56;   // "ppm" neben den Ziffern, oben
constexpr int kIndoorGap = 8;             // zwischen Ziffern und "ppm"/Bewertung
constexpr int kIndoorTempBaseline = 108;
constexpr int kIndoorHumidityBaseline = 134;

// Darunter Sonne, UV-Index, Pollen
constexpr int kOutdoorLabelX = kMidX;
constexpr int kOutdoorValueX = kMidValueX;
constexpr int kOutdoorValueMaxWidth = kMidRight - kOutdoorValueX;
constexpr int kOutdoorFirstBaseline = 164;
constexpr int kOutdoorLineHeight = 26;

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
