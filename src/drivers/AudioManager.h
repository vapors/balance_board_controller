#pragma once

#include <Arduino.h>
#include "../core/EventBus.h"
#include "../core/ControllerState.h"

class AudioManager {
public:
  bool begin();
  void update(uint32_t nowMs, const ControllerState& state);
  void handleEvent(const Event& event);
  void stop();

private:
  void playTone(float frequencyHz, uint16_t durationMs, float gain = 0.2f);
  bool i2sInit();

  bool ready_ = false;
  uint32_t lastPlayMs_ = 0;
};
