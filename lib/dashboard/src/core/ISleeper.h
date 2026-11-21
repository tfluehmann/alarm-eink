#pragma once

namespace dash {

// Blockierendes Warten (Geraet: delay(); Tests: Fake, das die Fake-Uhr weiterstellt).
class ISleeper {
 public:
  virtual ~ISleeper() = default;
  virtual void sleepMs(unsigned long ms) = 0;
};

}  // namespace dash
