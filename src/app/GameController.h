#pragma once

#include "../core/ControllerState.h"
#include "../core/EventBus.h"

class GameController {
public:
  void begin(ControllerState& state);
  void update(uint32_t nowMs, ControllerState& state);
  void handleEvent(const Event& event, ControllerState& state);

private:
  uint32_t lastModeChangeMs_ = 0;
};
