#pragma once

#include "core/ControllerState.h"
#include "core/EventBus.h"
#include "drivers/AudioManager.h"
#include "drivers/HapticsManager.h"
#include "drivers/LedManager.h"

class FeedbackManager {
public:
  FeedbackManager(LedManager& ledManager, HapticsManager& hapticsManager, AudioManager& audioManager);

  void handleEvent(const Event& event);
  void update(uint32_t nowMs, const ControllerState& state);

private:
  LedManager& ledManager_;
  HapticsManager& hapticsManager_;
  AudioManager& audioManager_;
};
