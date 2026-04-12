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
  pendingTouchedMask_ = 0;
  pendingTouchedSinceMs_ = 0;
  return true;
}

void TouchManager::update(uint32_t nowMs, ControllerState& state) {
  if (!healthy_) {
    state.touchHealthy = false;
    return;
  }

  // Reinitialize if sensor appears saturated
  if (looksSaturated()) {
    healthy_ = touch_.begin(BoardConfig::TOUCH_ADDR, wire_);
    if (!healthy_) {
      state.touchHealthy = false;
      return;
    }

    touch_.setThresholds(BoardConfig::TOUCH_THRESHOLD, BoardConfig::RELEASE_THRESHOLD);
    delay(50);

    lastTouchedMask_ = 0;
    pendingTouchedMask_ = 0;
    pendingTouchedSinceMs_ = 0;
  }

  const uint16_t rawTouched = touch_.touched() & BoardConfig::TOUCH_MASK;

  // Stability filter
  if (rawTouched != pendingTouchedMask_) {
    pendingTouchedMask_ = rawTouched;
    pendingTouchedSinceMs_ = nowMs;
    state.touchHealthy = healthy_;
    return;
  }

  // Require stable mask for a short time before accepting it
  if ((nowMs - pendingTouchedSinceMs_) < 25) {
    state.touchHealthy = healthy_;
    return;
  }

  const uint16_t touched = pendingTouchedMask_;

  if (touched != lastTouchedMask_) {
    publishEdgeEvents(touched, lastTouchedMask_, nowMs, state);
    lastTouchedMask_ = touched;
  }

  rebuildDpadState(touched, state);
  state.touchHealthy = healthy_;
}

void TouchManager::publishEdgeEvents(uint16_t touched, uint16_t previous, uint32_t nowMs, ControllerState& state) {
  // Center priority: if center is pressed, treat it as center only.
  const bool prevCenter = (previous & 0x0009) == 0x0009;
  const bool nowCenter  = (touched & 0x0009) == 0x0009;

  const bool prevUp    = !prevCenter && ((previous & 0x0010) != 0);
  const bool prevDown  = !prevCenter && ((previous & 0x0004) != 0);  // swapped
  const bool prevLeft  = !prevCenter && ((previous & 0x0001) != 0);  // swapped
  const bool prevRight = !prevCenter && ((previous & 0x0002) != 0);

  const bool nowUp    = !nowCenter && ((touched & 0x0010) != 0);
  const bool nowDown  = !nowCenter && ((touched & 0x0004) != 0);      // swapped
  const bool nowLeft  = !nowCenter && ((touched & 0x0001) != 0);      // swapped
  const bool nowRight = !nowCenter && ((touched & 0x0002) != 0);

  struct EdgeInfo {
    bool was;
    bool now;
    InputId id;
  };

  const EdgeInfo edges[5] = {
      {prevUp, nowUp, InputId::TOUCH_UP},
      {prevDown, nowDown, InputId::TOUCH_DOWN},
      {prevLeft, nowLeft, InputId::TOUCH_LEFT},
      {prevRight, nowRight, InputId::TOUCH_RIGHT},
      {prevCenter, nowCenter, InputId::TOUCH_CENTER},
  };

  for (const auto& e : edges) {
    if (e.was == e.now) {
      continue;
    }

    Event event;
    event.id = e.id;
    event.timestampMs = nowMs;
    event.type = e.now ? EventType::TOUCH_DOWN : EventType::TOUCH_UP;
    eventBus_->push(event);

    state.anyInputActive = true;
    state.lastInputMs = nowMs;
  }
}

bool TouchManager::looksSaturated() {
  for (uint8_t i = 0; i < 6; ++i) {
    if (touch_.baselineData(i) != 1020 || touch_.filteredData(i) != 65535) {
      return false;
    }
  }
  return true;
}

void TouchManager::rebuildDpadState(uint16_t touched, ControllerState& state) {
  // Center priority: if center combo is active, suppress directions
  const bool center = (touched & 0x0009) == 0x0009;

  state.dpad.center = center;
  state.dpad.up     = !center && ((touched & 0x0010) != 0);
  state.dpad.down   = !center && ((touched & 0x0004) != 0);  // swapped
  state.dpad.left   = !center && ((touched & 0x0001) != 0);  // swapped
  state.dpad.right  = !center && ((touched & 0x0002) != 0);
}

InputId TouchManager::electrodeToInputId(uint8_t electrode) const {
  switch (electrode) {
    case 0: return InputId::TOUCH_LEFT;    // swapped
    case 1: return InputId::TOUCH_RIGHT;
    case 2: return InputId::TOUCH_DOWN;    // swapped
    case 4: return InputId::TOUCH_UP;
    default: return InputId::TOUCH_CENTER;
  }
}