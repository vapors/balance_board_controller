#include "app/GameController.h"

#include <Arduino.h>

#include "core/BoardConfig.h"

void GameController::begin(ControllerState& state, EventBus& eventBus) {
  eventBus_ = &eventBus;
  bootStartedMs_ = millis();

  state.profile = RuntimeProfile::PROFILE_GAME;
  state.outputMode = ControllerOutputMode::OUTPUT_LOCAL_ONLY;

  enterMode(SystemMode::MODE_BOOT, state);
}

void GameController::handleEvent(const Event& event, ControllerState& state) {
  if (state.mode == SystemMode::MODE_DEMO) {
    if (event.type == EventType::BUTTON_DOWN) {
      if (event.id == InputId::BTN_4) {
        state.demo.sceneIndex = (state.demo.sceneIndex + 1) % 4;
        state.demo.sceneStartedMs = millis();
        pushSimpleEvent(EventType::DEMO_SCENE_CHANGED, state.demo.sceneIndex);
        return;
      }

      if (event.id == InputId::BTN_3) {
        state.demo.sceneIndex = (state.demo.sceneIndex + 3) % 4;
        state.demo.sceneStartedMs = millis();
        pushSimpleEvent(EventType::DEMO_SCENE_CHANGED, state.demo.sceneIndex);
        return;
      }
    }

    // In demo mode, touch should not auto-advance scenes anymore.
    if (event.type == EventType::TOUCH_DOWN) {
      return;
    }
  }
}

void GameController::update(uint32_t nowMs, ControllerState& state) {
  handleGlobalChords(nowMs, state);

  if (state.mode == SystemMode::MODE_BOOT && (nowMs - bootStartedMs_) > 1200) {
    applyProfile(state.profile, state);
  }

  if (state.mode == SystemMode::MODE_DEMO) {
    stepDemoScene(nowMs, state);
    injectDemoInputs(nowMs, state);
  }
}

void GameController::enterMode(SystemMode mode, ControllerState& state) {
  state.mode = mode;

  if (mode == SystemMode::MODE_DEMO) {
    state.demo.active = true;
    state.demo.sceneIndex = 0;
    state.demo.sceneStartedMs = millis();
  } else {
    state.demo.active = false;
  }

  pushSimpleEvent(EventType::MODE_CHANGED, static_cast<int>(mode));
}

void GameController::applyProfile(RuntimeProfile profile, ControllerState& state) {
  state.profile = profile;

  switch (profile) {
    case RuntimeProfile::PROFILE_GAME:
      state.outputMode = ControllerOutputMode::OUTPUT_LOCAL_ONLY;
      enterMode(SystemMode::MODE_IDLE, state);
      break;

    case RuntimeProfile::PROFILE_GAMEPAD:
      state.outputMode = ControllerOutputMode::OUTPUT_BLE_GAMEPAD;
      enterMode(SystemMode::MODE_BLE_GAMEPAD, state);
      break;

    case RuntimeProfile::PROFILE_HYBRID:
      state.outputMode = ControllerOutputMode::OUTPUT_HYBRID;
      enterMode(SystemMode::MODE_IDLE, state);
      break;

    case RuntimeProfile::PROFILE_DEMO:
      state.outputMode = ControllerOutputMode::OUTPUT_LOCAL_ONLY;
      enterMode(SystemMode::MODE_DEMO, state);
      break;

    default:
      state.outputMode = ControllerOutputMode::OUTPUT_LOCAL_ONLY;
      enterMode(SystemMode::MODE_IDLE, state);
      break;
  }

  pushSimpleEvent(EventType::PROFILE_CHANGED, static_cast<int>(profile));
  pushSimpleEvent(EventType::OUTPUT_MODE_CHANGED, static_cast<int>(state.outputMode));
}

void GameController::cycleProfile(ControllerState& state) {
  RuntimeProfile nextProfile = RuntimeProfile::PROFILE_GAME;

  switch (state.profile) {
    case RuntimeProfile::PROFILE_GAME:
      nextProfile = RuntimeProfile::PROFILE_GAMEPAD;
      break;
    case RuntimeProfile::PROFILE_GAMEPAD:
      nextProfile = RuntimeProfile::PROFILE_HYBRID;
      break;
    case RuntimeProfile::PROFILE_HYBRID:
      nextProfile = RuntimeProfile::PROFILE_DEMO;
      break;
    case RuntimeProfile::PROFILE_DEMO:
    default:
      nextProfile = RuntimeProfile::PROFILE_GAME;
      break;
  }

  applyProfile(nextProfile, state);
}

void GameController::handleGlobalChords(uint32_t nowMs, ControllerState& state) {
  const bool btn1 = state.buttons.b1;
  const bool btn2 = state.buttons.b2;
  const bool btn3 = state.buttons.b3;
  const bool btn4 = state.buttons.b4;

  const bool modeChord = btn1 && btn2;
  const bool resetChord = btn3 && btn4;

  if (modeChord) {
    if (!modeChordLatched_) {
      modeChordLatched_ = true;
      modeChordStartMs_ = nowMs;
    } else if ((nowMs - modeChordStartMs_) >= BoardConfig::MODE_CHORD_HOLD_MS) {
      cycleProfile(state);

      // require release before retrigger
      modeChordLatched_ = false;
      modeChordStartMs_ = nowMs + 100000UL;
    }
  } else {
    modeChordLatched_ = false;
    modeChordStartMs_ = 0;
  }

  if (nowMs < resetReleaseLockoutUntilMs_) {
    state.resetArmed = false;
    state.resetHoldProgress = 0;
    return;
  }

  if (resetChord) {
    if (!resetChordLatched_) {
      resetChordLatched_ = true;
      resetChordStartMs_ = nowMs;
    } else {
      const uint32_t heldMs = nowMs - resetChordStartMs_;
      state.resetArmed = true;

      if (heldMs >= BoardConfig::RESET_HOLD_MS) {
        state.resetHoldProgress = 255;
        pushSimpleEvent(EventType::BUTTON_DOWN, 99);
        delay(50);
        ESP.restart();
      } else {
        state.resetHoldProgress = static_cast<uint8_t>((heldMs * 255UL) / BoardConfig::RESET_HOLD_MS);
      }
    }
  } else {
    if (resetChordLatched_) {
      resetChordLatched_ = false;
      resetChordStartMs_ = 0;
      resetReleaseLockoutUntilMs_ = nowMs + BoardConfig::RESET_REARM_LOCKOUT_MS;
    }
    state.resetArmed = false;
    state.resetHoldProgress = 0;
  }
}

void GameController::stepDemoScene(uint32_t nowMs, ControllerState& state) {
  (void)nowMs;
  (void)state;
  // Manual scene control only in demo mode.
}

void GameController::injectDemoInputs(uint32_t nowMs, ControllerState& state) {
  if ((nowMs - lastDemoInjectMs_) < 220) {
    return;
  }
  lastDemoInjectMs_ = nowMs;

  // Only scene 3 injects synthetic D-pad activity.
  // Do NOT clear real D-pad input in scenes 0, 1, or 2.
  if ((state.demo.sceneIndex % 4) != 3) {
    return;
  }

  state.dpad = {};
  switch ((nowMs / 300) % 5) {
    case 0: state.dpad.up = true; break;
    case 1: state.dpad.right = true; break;
    case 2: state.dpad.down = true; break;
    case 3: state.dpad.left = true; break;
    case 4: state.dpad.center = true; break;
  }
}

void GameController::pushSimpleEvent(EventType type, int value) {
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