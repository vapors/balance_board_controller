#pragma once

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "../core/ControllerState.h"
#include "../core/EventBus.h"

class LedManager {
public:
  bool begin();
  void update(uint32_t nowMs, const ControllerState& state);
  void handleEvent(const Event& event);
  void clear();

private:
  uint32_t colorForInput(InputId id) const;
  void renderBase(const ControllerState& state);
  void renderFlash(uint32_t nowMs);

  Adafruit_NeoPixel strip1_;
  Adafruit_NeoPixel strip2_;
  bool ready_ = false;

  uint32_t flashColor_ = 0;
  uint32_t flashUntilMs_ = 0;
};
