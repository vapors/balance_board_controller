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
  if (eventBus_ == nullptr) return;

  for (int i = 0; i < 4; ++i) {
    //const bool raw = digitalRead(BoardConfig::BUTTON_PINS[i]) == LOW;
    const bool raw = digitalRead(kButtonPins[i]) == LOW;
    // Detect raw change → reset debounce timer
    if (raw != lastRawStates_[i]) {
      lastRawStates_[i] = raw;
      lastDebounceMs_[i] = nowMs;
    }

    // Wait until stable
    if ((nowMs - lastDebounceMs_[i]) < BoardConfig::BUTTON_DEBOUNCE_MS) {
      continue;
    }

    // If stable state changed → emit event
    if (lastStates_[i] != raw) {
      lastStates_[i] = raw;

      const InputId id = static_cast<InputId>(
        static_cast<int>(InputId::BTN_1) + i
      );

      Event event;
      event.type = raw ? EventType::BUTTON_DOWN : EventType::BUTTON_UP;
      event.id = id;
      event.value = raw ? 1 : 0;
      event.timestampMs = nowMs;

      eventBus_->push(event);
    }
  }

  // Update controller state
  state.buttons.b1 = lastStates_[0];
  state.buttons.b2 = lastStates_[1];
  state.buttons.b3 = lastStates_[2];
  state.buttons.b4 = lastStates_[3];
}