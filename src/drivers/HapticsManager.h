#pragma once

#include <Arduino.h>
#include "../core/EventBus.h"
#include "../core/ControllerState.h"

class HapticsManager {
public:
  bool begin();
  void update(uint32_t nowMs, const ControllerState& state);
  void handleEvent(const Event& event);
  void stopAll();

private:
  void setMotor(uint8_t index, uint8_t value);
  void pulseMask(uint8_t motorMask, uint8_t intensity, uint32_t untilMs);

  bool ready_ = false;
  uint8_t pulseMask_ = 0;
  uint8_t intensity_ = 0;
  uint32_t pulseUntilMs_ = 0;
};
