#include "GameController.h"

void GameController::begin(ControllerState& state) {
  state.mode = SystemMode::Idle;
}

void GameController::update(uint32_t nowMs, ControllerState& state) {
  state.anyInputActive = state.dpad.up || state.dpad.down || state.dpad.left || state.dpad.right || state.dpad.center ||
                         state.buttons.b1 || state.buttons.b2 || state.buttons.b3 || state.buttons.b4;

  if (state.anyInputActive) {
    state.lastInputMs = nowMs;
  }

  if (state.mode != SystemMode::Menu && (nowMs - state.lastInputMs) > 15000) {
    state.mode = SystemMode::Idle;
  }
}

void GameController::handleEvent(const Event& event, ControllerState& state) {
  switch (event.type) {
    case EventType::ButtonDown:
      if (event.id == InputId::Button1) {
        state.mode = SystemMode::Menu;
        lastModeChangeMs_ = event.timestampMs;
      } else if (event.id == InputId::Button2) {
        state.mode = SystemMode::Controller;
        lastModeChangeMs_ = event.timestampMs;
      } else if (event.id == InputId::Button3) {
        state.mode = SystemMode::Game;
        lastModeChangeMs_ = event.timestampMs;
      } else if (event.id == InputId::Button4) {
        state.mode = SystemMode::Calibration;
        lastModeChangeMs_ = event.timestampMs;
      }
      break;

    case EventType::Shake:
      state.mode = SystemMode::Game;
      lastModeChangeMs_ = event.timestampMs;
      break;

    default:
      break;
  }
}
