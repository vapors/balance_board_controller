#include "app/FeedbackManager.h"

FeedbackManager::FeedbackManager(LedManager& ledManager, HapticsManager& hapticsManager, AudioManager& audioManager)
    : ledManager_(ledManager), hapticsManager_(hapticsManager), audioManager_(audioManager) {}

void FeedbackManager::handleEvent(const Event& event) {
  ledManager_.handleEvent(event);

  if (event.type != EventType::TOUCH_DOWN && event.type != EventType::TOUCH_UP) {
    if (event.type == EventType::DEMO_SCENE_CHANGED) {
      audioManager_.stopNow();
    }

    hapticsManager_.handleEvent(event);
    audioManager_.handleEvent(event);
  }

  if (event.type == EventType::DEMO_SCENE_CHANGED) {
    ledManager_.setDemoFlash(0x202020);
    hapticsManager_.triggerDemoPulse((event.value % 3) + 1);
  }

  if (event.type == EventType::PROFILE_CHANGED) {
    hapticsManager_.triggerDemoPulse((event.value % 3) + 1);
  }
}

void FeedbackManager::update(uint32_t nowMs, const ControllerState& state) {
  ledManager_.update(nowMs, state);
  hapticsManager_.update(nowMs, state);
  audioManager_.update(nowMs, state);
}
