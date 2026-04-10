#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPR121.h>
#include "../core/ControllerState.h"
#include "../core/EventBus.h"

class TouchManager {
public:
  bool begin(TwoWire& wire, EventBus& eventBus);
  void update(uint32_t nowMs, ControllerState& state);

  bool isHealthy() const { return healthy_; }
  uint16_t rawTouchedMask() const { return lastTouchedMask_; }

private:
  void emitEdgeEvents(uint16_t previousMask, uint16_t currentMask, uint32_t nowMs);
  bool sensorLooksSaturated() const;
  void applyLogicalState(uint16_t currentMask, ControllerState& state);
  InputId electrodeToInputId(uint8_t electrode) const;

  Adafruit_MPR121 mpr121_;
  EventBus* eventBus_ = nullptr;
  uint16_t lastTouchedMask_ = 0;
  bool healthy_ = false;
  uint32_t lastRecoveryMs_ = 0;
};
