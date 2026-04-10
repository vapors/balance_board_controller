#pragma once

#include <Arduino.h>
#include "../core/ControllerState.h"
#include "../core/EventBus.h"

class ButtonManager {
public:
  void begin(EventBus& eventBus);
  void update(uint32_t nowMs, ControllerState& state);

private:
  void emitButtonEvent(uint8_t index, bool pressed, uint32_t nowMs);
  InputId buttonIndexToId(uint8_t index) const;

  EventBus* eventBus_ = nullptr;
  bool lastStable_[4] = {false, false, false, false};
  bool lastRead_[4] = {false, false, false, false};
  uint32_t debounceStartMs_[4] = {0, 0, 0, 0};
  static constexpr uint32_t DEBOUNCE_MS = 12;
};
