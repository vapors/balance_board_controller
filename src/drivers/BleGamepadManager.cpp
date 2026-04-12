#include "drivers/BleGamepadManager.h"

#include <algorithm>

#include "core/BoardConfig.h"
#include "core/TiltMapping.h"

namespace {
constexpr uint32_t kBleSubprofileChordHoldMs = 500;
constexpr uint32_t kBleSubprofileMenuTimeoutMs = 3000;
}

bool BleGamepadManager::begin(EventBus& eventBus, ControllerState& state) {
  eventBus_ = &eventBus;
  bleGamepad_.begin();
  state.ble.enabled = true;
  state.ble.connected = bleGamepad_.isConnected();
  lastConnected_ = state.ble.connected;

  currentSubprofile_ = ControlProfile::BALANCE_BOARD;
  subprofileMenuActive_ = false;
  subprofileMenuLastActionMs_ = 0;
  subprofileChordLatched_ = false;
  subprofileChordStartMs_ = 0;

  lastBtn1Physical_ = false;
  lastBtn3Physical_ = false;
  lastBtn4Physical_ = false;

  return true;
}

void BleGamepadManager::pushSimpleEvent(EventType type, int value) {
  if (eventBus_ == nullptr) {
    return;
  }

  Event event;
  event.type = type;
  event.id = InputId::NONE;
  event.value = value;
  event.timestampMs = millis();
  eventBus_->push(event);
}

bool BleGamepadManager::useBleSubprofileMenu(const ControllerState& state) const {
  return state.outputMode == ControllerOutputMode::OUTPUT_BLE_GAMEPAD;
}

void BleGamepadManager::cycleSubprofileForward() {
  switch (currentSubprofile_) {
    case ControlProfile::BALANCE_BOARD:
      currentSubprofile_ = ControlProfile::STEERING_BOARD;
      break;
    case ControlProfile::STEERING_BOARD:
      currentSubprofile_ = ControlProfile::HYBRID_TILT;
      break;
    case ControlProfile::HYBRID_TILT:
    default:
      currentSubprofile_ = ControlProfile::BALANCE_BOARD;
      break;
  }

  pushSimpleEvent(EventType::BLE_SUBPROFILE_CHANGED, static_cast<int>(currentSubprofile_));
}

void BleGamepadManager::cycleSubprofileBackward() {
  switch (currentSubprofile_) {
    case ControlProfile::BALANCE_BOARD:
      currentSubprofile_ = ControlProfile::HYBRID_TILT;
      break;
    case ControlProfile::STEERING_BOARD:
      currentSubprofile_ = ControlProfile::BALANCE_BOARD;
      break;
    case ControlProfile::HYBRID_TILT:
    default:
      currentSubprofile_ = ControlProfile::STEERING_BOARD;
      break;
  }

  pushSimpleEvent(EventType::BLE_SUBPROFILE_CHANGED, static_cast<int>(currentSubprofile_));
}

void BleGamepadManager::updateSubprofileMenu(uint32_t nowMs, const ControllerState& state) {
  const bool btn1 = state.buttons.b1;
  const bool btn3 = state.buttons.b3;
  const bool btn4 = state.buttons.b4;

  if (!useBleSubprofileMenu(state)) {
    subprofileMenuActive_ = false;
    subprofileChordLatched_ = false;
    subprofileChordStartMs_ = 0;
    lastBtn1Physical_ = btn1;
    lastBtn3Physical_ = btn3;
    lastBtn4Physical_ = btn4;
    return;
  }

  const bool chord = btn1 && btn4;

  if (!subprofileMenuActive_) {
    if (chord) {
      if (!subprofileChordLatched_) {
        subprofileChordLatched_ = true;
        subprofileChordStartMs_ = nowMs;
      } else if ((nowMs - subprofileChordStartMs_) >= kBleSubprofileChordHoldMs) {
        subprofileMenuActive_ = true;
        subprofileMenuLastActionMs_ = nowMs;
        subprofileChordLatched_ = false;
        subprofileChordStartMs_ = 0;
        pushSimpleEvent(EventType::BLE_SUBPROFILE_MENU_ENTER, static_cast<int>(currentSubprofile_));
      }
    } else {
      subprofileChordLatched_ = false;
      subprofileChordStartMs_ = 0;
    }

    lastBtn1Physical_ = btn1;
    lastBtn3Physical_ = btn3;
    lastBtn4Physical_ = btn4;
    return;
  }

  // Menu is active
  if ((nowMs - subprofileMenuLastActionMs_) >= kBleSubprofileMenuTimeoutMs) {
    subprofileMenuActive_ = false;
    pushSimpleEvent(EventType::BLE_SUBPROFILE_MENU_EXIT, static_cast<int>(currentSubprofile_));
  }

  const bool btn3Rising = btn3 && !lastBtn3Physical_;
  const bool btn4Rising = btn4 && !lastBtn4Physical_;
  const bool btn1Rising = btn1 && !lastBtn1Physical_;

  if (btn4Rising && !btn1) {
    cycleSubprofileForward();
    subprofileMenuLastActionMs_ = nowMs;
  }

  if (btn3Rising) {
    cycleSubprofileBackward();
    subprofileMenuLastActionMs_ = nowMs;
  }

  if (btn1Rising && !btn4) {
    subprofileMenuActive_ = false;
    pushSimpleEvent(EventType::BLE_SUBPROFILE_MENU_EXIT, static_cast<int>(currentSubprofile_));
  }

  lastBtn1Physical_ = btn1;
  lastBtn3Physical_ = btn3;
  lastBtn4Physical_ = btn4;
}

void BleGamepadManager::update(uint32_t nowMs, ControllerState& state) {
  state.ble.connected = bleGamepad_.isConnected();
  if (state.ble.connected != lastConnected_) {
    Event event;
    event.timestampMs = millis();
    event.type = state.ble.connected ? EventType::BLE_CONNECTED : EventType::BLE_DISCONNECTED;
    eventBus_->push(event);
    lastConnected_ = state.ble.connected;
  }

  updateSubprofileMenu(nowMs, state);

  if (!state.ble.connected || state.outputMode == ControllerOutputMode::OUTPUT_LOCAL_ONLY) {
    return;
  }

  syncButtons(state);
  syncHat(state);
  syncAxes(state);
}

int16_t BleGamepadManager::mapTiltToAxis(float deg) const {
  return TiltMapping::normalizedToBleAxis(TiltMapping::normalizePitch(deg));
}

BleGamepadManager::ControlProfile BleGamepadManager::controlProfileFromState(const ControllerState& state) const {
  if (state.outputMode == ControllerOutputMode::OUTPUT_BLE_GAMEPAD) {
    return currentSubprofile_;
  }

  switch (state.profile) {
    case RuntimeProfile::PROFILE_HYBRID:
      return ControlProfile::HYBRID_TILT;
    case RuntimeProfile::PROFILE_GAMEPAD:
      return ControlProfile::STEERING_BOARD;
    case RuntimeProfile::PROFILE_GAME:
    default:
      return ControlProfile::BALANCE_BOARD;
  }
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
  bool now[4] = {
      state.buttons.b1,
      state.buttons.b2,
      state.buttons.b3,
      state.buttons.b4
  };

  // While subprofile menu is active, reserve these buttons.
  if (subprofileMenuActive_) {
    now[0] = false;  // BTN1
    now[2] = false;  // BTN3
    now[3] = false;  // BTN4
  }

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

void BleGamepadManager::computeAxesForProfile(const ControllerState& state, int16_t& outX, int16_t& outY) const {
  const float normRoll = TiltMapping::normalizeRoll(state.imu.rollDeg);
  const float normPitch = TiltMapping::normalizePitch(-state.imu.pitchDeg);

  switch (controlProfileFromState(state)) {
    case ControlProfile::BALANCE_BOARD: {
      outX = TiltMapping::normalizedToBleAxis(normRoll);
      outY = TiltMapping::normalizedToBleAxis(normPitch);
      break;
    }

    case ControlProfile::STEERING_BOARD: {
      const float steeringX = TiltMapping::scaleSigned(normRoll, 1.10f);
      outX = TiltMapping::normalizedToBleAxis(steeringX);
      outY = TiltMapping::normalizedToBleAxis(0.0f);
      break;
    }

    case ControlProfile::HYBRID_TILT: {
      const float hybridX = TiltMapping::scaleSigned(normRoll, 1.0f);
      const float hybridY = TiltMapping::scaleSigned(normPitch, 0.70f);
      outX = TiltMapping::normalizedToBleAxis(hybridX);
      outY = TiltMapping::normalizedToBleAxis(hybridY);
      break;
    }
  }
}

void BleGamepadManager::syncAxes(const ControllerState& state) {
  int16_t x = lastX_;
  int16_t y = lastY_;

  computeAxesForProfile(state, x, y);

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