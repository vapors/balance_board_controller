#include "drivers/ButtonManager.h"

#include <Arduino.h>

#include "core/BoardConfig.h"

namespace {
const int kButtonPins[4] = {
    BoardConfig::PIN_BTN_1,
    BoardConfig::PIN_BTN_2,
    BoardConfig::PIN_BTN_3,
    BoardConfig::PIN_BTN_4,
};

InputId indexToInputId(uint8_t index) {
  switch (index) {
    case 0: return InputId::BTN_1;
    case 1: return InputId::BTN_2;
    case 2: return InputId::BTN_3;
    case 3: return InputId::BTN_4;
    default: return InputId::NONE;
  }
}
} // namespace

void ButtonManager::begin(EventBus& eventBus) {
  eventBus_ = &eventBus;
  for (int pin : kButtonPins) {
    pinMode(pin, INPUT_PULLUP);
  }
  for (uint8_t i = 0; i < 4; ++i) {
    lastStates_[i] = (digitalRead(kButtonPins[i]) == LOW);
  }
}

void ButtonManager::update(uint32_t nowMs, ControllerState& state) {
  for (uint8_t i = 0; i < 4; ++i) {
    const bool pressed = (digitalRead(kButtonPins[i]) == LOW);
    if (pressed == lastStates_[i]) {
      continue;
    }

    if ((nowMs - lastDebounceMs_[i]) < 8) {
      continue;
    }
    lastDebounceMs_[i] = nowMs;
    lastStates_[i] = pressed;

    Event event;
    event.timestampMs = nowMs;
    event.id = indexToInputId(i);
    event.type = pressed ? EventType::BUTTON_DOWN : EventType::BUTTON_UP;
    eventBus_->push(event);

    switch (i) {
      case 0: state.buttons.b1 = pressed; break;
      case 1: state.buttons.b2 = pressed; break;
      case 2: state.buttons.b3 = pressed; break;
      case 3: state.buttons.b4 = pressed; break;
    }
    state.anyInputActive = true;
    state.lastInputMs = nowMs;
  }
  state.buttonsHealthy = true;
}
