#pragma once
#include <cstdarg>
#include <cstdio>

namespace dash {

// Log-Ausgabe (Geraet: Serial; Tests: verworfen oder aufgezeichnet).
class ILogger {
 public:
  virtual ~ILogger() = default;
  virtual void write(const char* line) = 0;

  void logf(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
    char buf[320];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof buf, fmt, args);
    va_end(args);
    write(buf);
  }
};

class NullLogger : public ILogger {
 public:
  void write(const char*) override {}
};

}  // namespace dash
