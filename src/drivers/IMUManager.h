#pragma once

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_BNO08x.h>
#include "../core/ControllerState.h"
#include "../core/EventBus.h"

class IMUManager {
public:
  bool begin(TwoWire& wire, EventBus& eventBus);
  void update(uint32_t nowMs, ControllerState& state);
  bool isHealthy() const { return healthy_; }

private:
  void processReport(const sh2_SensorValue_t& val, ControllerState& state);
  void updateDerivedState(uint32_t nowMs, ControllerState& state);
  void maybeEmitTiltChange(uint32_t nowMs, const ControllerState& state);

  Adafruit_BNO08x bno_{-1};
  EventBus* eventBus_ = nullptr;
  bool healthy_ = false;

  float qReal_ = 1.0f;
  float qI_ = 0.0f;
  float qJ_ = 0.0f;
  float qK_ = 0.0f;
  bool lastTiltForward_ = false;
  bool lastTiltBack_ = false;
  bool lastTiltLeft_ = false;
  bool lastTiltRight_ = false;
  bool lastShake_ = false;
};
