#pragma once
#include "core/StatusSources.h"

namespace dash {

// Netzwerkverbindung, die bei Bedarf (wieder) aufgebaut werden kann.
class INetwork : public INetworkStatus {
 public:
  virtual bool ensureConnected() = 0;
};

}  // namespace dash
