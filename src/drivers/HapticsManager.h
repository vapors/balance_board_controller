#pragma once

#include "core/ControllerState.h"
#include "core/EventBus.h"

class HapticsManager {
public:
  bool begin();
  void handleEvent(const Event& event);
  void update(uint32_t nowMs, const ControllerState& state);
  void triggerDemoPulse(uint8_t patternIndex);

private:
  void writeAll(uint8_t fl, uint8_t fr, uint8_t rl, uint8_t rr);
  uint8_t applyDeadzoneAndEasing(float value01, float deadzone01, uint8_t maxOutput);

  uint8_t demoPattern_ = 0;
  uint32_t transientUntilMs_ = 0;
  bool bleSubprofileMenuActive_ = false;
};