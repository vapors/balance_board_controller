#pragma once

#include <BleGamepad.h>

#include "core/ControllerState.h"
#include "core/EventBus.h"

class BleGamepadManager {
public:
  bool begin(EventBus& eventBus, ControllerState& state);
  void update(uint32_t nowMs, ControllerState& state);

private:
  int16_t mapTiltToAxis(float deg) const;
  uint8_t currentHat(const ControllerState& state) const;
  void syncButtons(const ControllerState& state);
  void syncAxes(const ControllerState& state);
  void syncHat(const ControllerState& state);

  BleGamepad bleGamepad_;
  EventBus* eventBus_ = nullptr;

  bool lastConnected_ = false;
  uint8_t lastHat_ = HAT_CENTERED;
  int16_t lastX_ = 0;
  int16_t lastY_ = 0;
  bool lastButtons_[4] = {false, false, false, false};
};
