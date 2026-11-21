#pragma once
// Nur-Lese-Sichten fuer die Statuszeile (keine Abhaengigkeit zu Netzwerk- oder Datenquellen-Code).

#include <ctime>

namespace dash {

// Ist das Netzwerk verbunden?
class INetworkStatus {
 public:
  virtual ~INetworkStatus() = default;
  virtual bool isConnected() const = 0;
};

// Zeitpunkt des juengsten erfolgreichen Abrufs ueber alle Quellen (0 = nie).
class IDataFreshness {
 public:
  virtual ~IDataFreshness() = default;
  virtual time_t newestSuccess() const = 0;
};

}  // namespace dash
