#pragma once

#include <Arduino.h>

class PeriodicTask {
public:
  explicit PeriodicTask(uint32_t intervalMs = 0) : intervalMs_(intervalMs) {}

  void setInterval(uint32_t intervalMs) { intervalMs_ = intervalMs; }
  void reset(uint32_t now) { lastRunMs_ = now; }

  bool ready(uint32_t now) {
    if (intervalMs_ == 0) {
      return true;
    }
    if ((now - lastRunMs_) >= intervalMs_) {
      lastRunMs_ = now;
      return true;
    }
    return false;
  }

private:
  uint32_t intervalMs_ = 0;
  uint32_t lastRunMs_ = 0;
};
