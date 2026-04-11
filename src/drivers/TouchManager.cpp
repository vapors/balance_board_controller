#include "drivers/TouchManager.h"

#include "core/BoardConfig.h"

bool TouchManager::begin(TwoWire& wire, EventBus& eventBus) {
  wire_ = &wire;
  eventBus_ = &eventBus;
  healthy_ = touch_.begin(BoardConfig::TOUCH_ADDR, wire_);
  if (!healthy_) {
    return false;
  }
  touch_.setThresholds(BoardConfig::TOUCH_THRESHOLD, BoardConfig::RELEASE_THRESHOLD);
  delay(50);
  lastTouchedMask_ = 0;
  return true;
}

void TouchManager::update(uint32_t nowMs, ControllerState& state) {
  if (!healthy_) {
    return;
  }

  if (looksSaturated()) {
    healthy_ = touch_.begin(BoardConfig::TOUCH_ADDR, wire_);
    if (!healthy_) {
      state.touchHealthy = false;
      return;
    }
    touch_.setThresholds(BoardConfig::TOUCH_THRESHOLD, BoardConfig::RELEASE_THRESHOLD);
    lastTouchedMask_ = 0;
  }

  const uint16_t touched = touch_.touched() & BoardConfig::TOUCH_MASK;
  if (touched != lastTouchedMask_) {
    publishEdgeEvents(touched, lastTouchedMask_, nowMs, state);
    lastTouchedMask_ = touched;
  }
  rebuildDpadState(touched, state);
}

void TouchManager::publishEdgeEvents(uint16_t touched, uint16_t previous, uint32_t nowMs, ControllerState& state) {
  for (uint8_t i = 0; i < 5; ++i) {
    const bool was = previous & (1 << i);
    const bool now = touched & (1 << i);
    if (was == now) {
      continue;
    }

    Event event;
    event.id = electrodeToInputId(i);
    event.timestampMs = nowMs;
    event.type = now ? EventType::TOUCH_DOWN : EventType::TOUCH_UP;
    eventBus_->push(event);

    state.anyInputActive = true;
    state.lastInputMs = nowMs;
  }
}

bool TouchManager::looksSaturated() {
  for (uint8_t i = 0; i < 5; ++i) {
    if (touch_.baselineData(i) != 1020 || touch_.filteredData(i) != 65535) {
      return false;
    }
  }
  return true;
}

void TouchManager::rebuildDpadState(uint16_t touched, ControllerState& state) {
  state.dpad.up = touched & (1 << 0);
  state.dpad.down = touched & (1 << 1);
  state.dpad.left = touched & (1 << 2);
  state.dpad.right = touched & (1 << 3);
  state.dpad.center = touched & (1 << 4);
  state.touchHealthy = healthy_;
}

InputId TouchManager::electrodeToInputId(uint8_t electrode) const {
  switch (electrode) {
    case 0: return InputId::TOUCH_UP;
    case 1: return InputId::TOUCH_DOWN;
    case 2: return InputId::TOUCH_LEFT;
    case 3: return InputId::TOUCH_RIGHT;
    case 4: return InputId::TOUCH_CENTER;
    default: return InputId::NONE;
  }
}
