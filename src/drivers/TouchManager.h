#pragma once

#include <Adafruit_MPR121.h>
#include <Wire.h>

#include "core/ControllerState.h"
#include "core/EventBus.h"

class TouchManager {
public:
  bool begin(TwoWire& wire, EventBus& eventBus);
  void update(uint32_t nowMs, ControllerState& state);
  bool healthy() const { return healthy_; }

private:
  void publishEdgeEvents(uint16_t touched, uint16_t previous, uint32_t nowMs, ControllerState& state);
  bool looksSaturated();
  void rebuildDpadState(uint16_t touched, ControllerState& state);
  InputId electrodeToInputId(uint8_t electrode) const;

  Adafruit_MPR121 touch_;
  TwoWire* wire_ = nullptr;
  EventBus* eventBus_ = nullptr;

  uint16_t lastTouchedMask_ = 0;
  uint16_t pendingTouchedMask_ = 0;
  uint32_t pendingTouchedSinceMs_ = 0;
  bool healthy_ = false;
};