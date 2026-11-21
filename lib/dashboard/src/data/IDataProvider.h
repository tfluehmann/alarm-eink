#pragma once
#include <ctime>

namespace dash {

// Eine Datenquelle (Wetter, Bitcoin, Kurs, ...). Neue Quellen implementieren
// dieses Interface und werden im FetchCoordinator registriert (OCP).
class IDataProvider {
 public:
  virtual ~IDataProvider() = default;
  // Name fuer Log-Ausgaben
  virtual const char* name() const = 0;
  virtual int intervalMinutes() const = 0;
  // Holt neue Daten. Bei Fehler bleiben die bisherigen Daten unveraendert.
  virtual bool fetch(time_t now) = 0;
};

}  // namespace dash
