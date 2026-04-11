#pragma once

#include <Adafruit_BNO08x.h>
#include <Wire.h>

#include "core/ControllerState.h"
#include "core/EventBus.h"

class IMUManager {
public:
  bool begin(TwoWire& wire, EventBus& eventBus);
  void update(uint32_t nowMs, ControllerState& state);

private:
  void updateEulerFromQuat(float qr, float qi, float qj, float qk, ControllerState& state);
  void updateTiltFlags(ControllerState& state, uint32_t nowMs);

  Adafruit_BNO08x bno_{-1};
  EventBus* eventBus_ = nullptr;
  bool healthy_ = false;
  bool lastTiltForward_ = false;
  bool lastTiltBack_ = false;
  bool lastTiltLeft_ = false;
  bool lastTiltRight_ = false;
};
