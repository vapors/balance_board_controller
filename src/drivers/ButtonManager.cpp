#include "ButtonManager.h"
#include "../core/BoardConfig.h"

namespace {
const int kButtonPins[4] = {
  BoardConfig::PIN_BTN_1,
  BoardConfig::PIN_BTN_2,
  BoardConfig::PIN_BTN_3,
  BoardConfig::PIN_BTN_4,
};
}

void ButtonManager::begin(EventBus& eventBus) {
  eventBus_ = &eventBus;
  for (int pin : kButtonPins) {
    pinMode(pin, INPUT_PULLUP);
  }
}

void ButtonManager::update(uint32_t nowMs, ControllerState& state) {
  bool* logicalButtons[4] = {&state.buttons.b1, &state.buttons.b2, &state.buttons.b3, &state.buttons.b4};
  state.buttonsHealthy = true;

  for (uint8_t i = 0; i < 4; ++i) {
    const bool pressed = (digitalRead(kButtonPins[i]) == LOW);

    if (pressed != lastRead_[i]) {
      lastRead_[i] = pressed;
      debounceStartMs_[i] = nowMs;
    }

    if ((nowMs - debounceStartMs_[i]) >= DEBOUNCE_MS && pressed != lastStable_[i]) {
      lastStable_[i] = pressed;
      *logicalButtons[i] = pressed;
      emitButtonEvent(i, pressed, nowMs);
    } else {
      *logicalButtons[i] = lastStable_[i];
    }
  }
}

void ButtonManager::emitButtonEvent(uint8_t index, bool pressed, uint32_t nowMs) {
  if (eventBus_ == nullptr) {
    return;
  }

  Event event;
  event.type = pressed ? EventType::ButtonDown : EventType::ButtonUp;
  event.id = buttonIndexToId(index);
  event.timestampMs = nowMs;
  eventBus_->push(event);
}

InputId ButtonManager::buttonIndexToId(uint8_t index) const {
  switch (index) {
    case 0: return InputId::Button1;
    case 1: return InputId::Button2;
    case 2: return InputId::Button3;
    case 3: return InputId::Button4;
    default: return InputId::None;
  }
}
