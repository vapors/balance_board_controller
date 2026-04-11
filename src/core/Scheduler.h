#pragma once

#include <Arduino.h>

class PeriodicTask {
public:
  explicit PeriodicTask(uint32_t intervalMs) : intervalMs_(intervalMs) {}

  bool ready(uint32_t nowMs) {
    if ((nowMs - lastRunMs_) >= intervalMs_) {
      lastRunMs_ = nowMs;
      return true;
    }
    return false;
  }

  void reset(uint32_t nowMs) { lastRunMs_ = nowMs; }
  uint32_t interval() const { return intervalMs_; }

private:
  uint32_t intervalMs_ = 0;
  uint32_t lastRunMs_ = 0;
};
