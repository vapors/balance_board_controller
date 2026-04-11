#include "drivers/BleGamepadManager.h"

#include <algorithm>

#include "core/BoardConfig.h"

bool BleGamepadManager::begin(EventBus& eventBus, ControllerState& state) {
  eventBus_ = &eventBus;
  bleGamepad_.begin();
  state.ble.enabled = true;
  state.ble.connected = bleGamepad_.isConnected();
  lastConnected_ = state.ble.connected;
  return true;
}

void BleGamepadManager::update(uint32_t nowMs, ControllerState& state) {
  (void)nowMs;
  state.ble.connected = bleGamepad_.isConnected();
  if (state.ble.connected != lastConnected_) {
    Event event;
    event.timestampMs = millis();
    event.type = state.ble.connected ? EventType::BLE_CONNECTED : EventType::BLE_DISCONNECTED;
    eventBus_->push(event);
    lastConnected_ = state.ble.connected;
  }

  if (!state.ble.connected || state.outputMode == ControllerOutputMode::OUTPUT_LOCAL_ONLY) {
    return;
  }

  syncButtons(state);
  syncHat(state);
  syncAxes(state);
}

int16_t BleGamepadManager::mapTiltToAxis(float deg) const {
  const float limited = std::max(-BoardConfig::TILT_MAX_DEG, std::min(BoardConfig::TILT_MAX_DEG, deg));
  const float normalized = limited / BoardConfig::TILT_MAX_DEG;
  return (int16_t)((normalized + 1.0f) * 16383.5f);
}

uint8_t BleGamepadManager::currentHat(const ControllerState& state) const {
  const bool u = state.dpad.up;
  const bool d = state.dpad.down;
  const bool l = state.dpad.left;
  const bool r = state.dpad.right;

  if (u && r) return HAT_UP_RIGHT;
  if (u && l) return HAT_UP_LEFT;
  if (d && r) return HAT_DOWN_RIGHT;
  if (d && l) return HAT_DOWN_LEFT;
  if (u) return HAT_UP;
  if (d) return HAT_DOWN;
  if (l) return HAT_LEFT;
  if (r) return HAT_RIGHT;
  return HAT_CENTERED;
}

void BleGamepadManager::syncButtons(const ControllerState& state) {
  const bool now[4] = {state.buttons.b1, state.buttons.b2, state.buttons.b3, state.buttons.b4};
  for (uint8_t i = 0; i < 4; ++i) {
    if (now[i] == lastButtons_[i]) {
      continue;
    }
    if (now[i]) {
      bleGamepad_.press(i + 1);
    } else {
      bleGamepad_.release(i + 1);
    }
    lastButtons_[i] = now[i];
  }
}

void BleGamepadManager::syncAxes(const ControllerState& state) {
  const int16_t x = mapTiltToAxis(state.imu.rollDeg);
  const int16_t y = mapTiltToAxis(-state.imu.pitchDeg);
  if (x != lastX_) {
    bleGamepad_.setX(x);
    lastX_ = x;
  }
  if (y != lastY_) {
    bleGamepad_.setY(y);
    lastY_ = y;
  }
}

void BleGamepadManager::syncHat(const ControllerState& state) {
  const uint8_t hat = currentHat(state);
  if (hat != lastHat_) {
    bleGamepad_.setHat1(hat);
    lastHat_ = hat;
  }
}
