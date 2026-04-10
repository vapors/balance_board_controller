#pragma once

#include "../core/EventBus.h"
#include "../core/ControllerState.h"
#include "../drivers/LedManager.h"
#include "../drivers/HapticsManager.h"
#include "../drivers/AudioManager.h"

class FeedbackManager {
public:
  FeedbackManager(LedManager& leds, HapticsManager& haptics, AudioManager& audio)
      : leds_(leds), haptics_(haptics), audio_(audio) {}

  void handleEvent(const Event& event);
  void update(uint32_t nowMs, const ControllerState& state);

private:
  LedManager& leds_;
  HapticsManager& haptics_;
  AudioManager& audio_;
};
