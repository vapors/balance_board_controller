#include "TouchManager.h"
#include "../core/BoardConfig.h"

bool TouchManager::begin(TwoWire& wire, EventBus& eventBus) {
  eventBus_ = &eventBus;

  healthy_ = mpr121_.begin(BoardConfig::TOUCH_ADDRESS, &wire);
  if (!healthy_) {
    return false;
  }

  mpr121_.setThresholds(BoardConfig::TOUCH_THRESHOLD, BoardConfig::RELEASE_THRESHOLD);
  delay(50);
  lastTouchedMask_ = 0;
  return true;
}

void TouchManager::update(uint32_t nowMs, ControllerState& state) {
  state.touchHealthy = healthy_;
  if (!healthy_) {
    return;
  }

  const uint16_t touched = mpr121_.touched() & BoardConfig::TOUCH_MASK;

  if (sensorLooksSaturated() && (nowMs - lastRecoveryMs_) > 500) {
    lastRecoveryMs_ = nowMs;
    healthy_ = mpr121_.begin(BoardConfig::TOUCH_ADDRESS, &Wire);
    if (healthy_) {
      mpr121_.setThresholds(BoardConfig::TOUCH_THRESHOLD, BoardConfig::RELEASE_THRESHOLD);
      lastTouchedMask_ = 0;
    }
    state.touchHealthy = healthy_;
    return;
  }

  if (touched != lastTouchedMask_) {
    emitEdgeEvents(lastTouchedMask_, touched, nowMs);
    lastTouchedMask_ = touched;
  }

  applyLogicalState(touched, state);
}

void TouchManager::emitEdgeEvents(uint16_t previousMask, uint16_t currentMask, uint32_t nowMs) {
  if (eventBus_ == nullptr) {
    return;
  }

  for (uint8_t electrode = 0; electrode < 5; ++electrode) {
    const bool wasTouched = (previousMask & (1U << electrode)) != 0;
    const bool isTouched = (currentMask & (1U << electrode)) != 0;
    if (wasTouched == isTouched) {
      continue;
    }

    Event event;
    event.type = isTouched ? EventType::TouchDown : EventType::TouchUp;
    event.id = electrodeToInputId(electrode);
    event.timestampMs = nowMs;
    eventBus_->push(event);
  }
}

bool TouchManager::sensorLooksSaturated() const {
  for (uint8_t i = 0; i < 5; ++i) {
    const uint16_t baseline = mpr121_.baselineData(i);
    const uint16_t filtered = mpr121_.filteredData(i);
    if (baseline != 1020 || filtered != 65535) {
      return false;
    }
  }
  return true;
}

void TouchManager::applyLogicalState(uint16_t currentMask, ControllerState& state) {
  state.dpad.up = (currentMask & (1U << 0)) != 0;
  state.dpad.down = (currentMask & (1U << 1)) != 0;
  state.dpad.left = (currentMask & (1U << 2)) != 0;
  state.dpad.right = (currentMask & (1U << 3)) != 0;
  state.dpad.center = (currentMask & (1U << 4)) != 0;
}

InputId TouchManager::electrodeToInputId(uint8_t electrode) const {
  switch (electrode) {
    case 0: return InputId::TouchUp;
    case 1: return InputId::TouchDown;
    case 2: return InputId::TouchLeft;
    case 3: return InputId::TouchRight;
    case 4: return InputId::TouchCenter;
    default: return InputId::None;
  }
}
