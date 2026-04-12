#pragma once

#include "core/ControllerState.h"
#include "core/EventBus.h"

class ButtonManager {
public:
  void begin(EventBus& eventBus);
  void update(uint32_t nowMs, ControllerState& state);

private:
  EventBus* eventBus_ = nullptr;
  bool lastStates_[4] = {false, false, false, false};
  bool lastRawStates_[4] = {false, false, false, false};
  uint32_t lastDebounceMs_[4] = {0, 0, 0, 0};
};
