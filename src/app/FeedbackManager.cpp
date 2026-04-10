#include "FeedbackManager.h"

void FeedbackManager::handleEvent(const Event& event) {
  leds_.handleEvent(event);
  haptics_.handleEvent(event);
  audio_.handleEvent(event);
}

void FeedbackManager::update(uint32_t nowMs, const ControllerState& state) {
  leds_.update(nowMs, state);
  haptics_.update(nowMs, state);
  audio_.update(nowMs, state);
}
