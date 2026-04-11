#pragma once

#include <Arduino.h>

#include "core/ControllerState.h"
#include "core/EventBus.h"

class GameController {
public:
  void begin(ControllerState& state, EventBus& eventBus);
  void handleEvent(const Event& event, ControllerState& state);
  void update(uint32_t nowMs, ControllerState& state);

private:
  void enterMode(SystemMode mode, ControllerState& state);
  void applyProfile(RuntimeProfile profile, ControllerState& state);
  void cycleProfile(ControllerState& state);
  void handleGlobalChords(uint32_t nowMs, ControllerState& state);
  void stepDemoScene(uint32_t nowMs, ControllerState& state);
  void injectDemoInputs(uint32_t nowMs, ControllerState& state);
  void pushSimpleEvent(EventType type, int value = 0);

  EventBus* eventBus_ = nullptr;
  uint32_t bootStartedMs_ = 0;
  uint32_t lastDemoInjectMs_ = 0;

  bool modeChordLatched_ = false;
  uint32_t modeChordStartMs_ = 0;

  bool resetChordLatched_ = false;
  uint32_t resetChordStartMs_ = 0;
  uint32_t resetReleaseLockoutUntilMs_ = 0;
};
