#pragma once

#include <BleGamepad.h>

#include "core/ControllerState.h"
#include "core/EventBus.h"

class BleGamepadManager {
public:
  bool begin(EventBus& eventBus, ControllerState& state);
  void update(uint32_t nowMs, ControllerState& state);

private:
  enum class ControlProfile : uint8_t {
    BALANCE_BOARD = 0,
    STEERING_BOARD,
    HYBRID_TILT,
  };

  int16_t mapTiltToAxis(float deg) const;
  uint8_t currentHat(const ControllerState& state) const;
  void syncButtons(const ControllerState& state);
  void syncAxes(const ControllerState& state);
  void syncHat(const ControllerState& state);

  ControlProfile controlProfileFromState(const ControllerState& state) const;
  void computeAxesForProfile(const ControllerState& state, int16_t& outX, int16_t& outY) const;

  void updateSubprofileMenu(uint32_t nowMs, const ControllerState& state);
  void cycleSubprofileForward();
  void cycleSubprofileBackward();
  bool useBleSubprofileMenu(const ControllerState& state) const;
  void pushSimpleEvent(EventType type, int value = 0);

 // BleGamepad bleGamepad_;

  BleGamepad bleGamepad_{
    "BalanceLAB RocketBoard Pro",   // Device Name
    "Pixel & Piece",       // Manufacturer
    100                    // Battery %
};

  EventBus* eventBus_ = nullptr;

  bool lastConnected_ = false;
  uint8_t lastHat_ = HAT_CENTERED;
  int16_t lastX_ = 0;
  int16_t lastY_ = 0;
  bool lastButtons_[4] = {false, false, false, false};

  ControlProfile currentSubprofile_ = ControlProfile::BALANCE_BOARD;

  bool subprofileMenuActive_ = false;
  uint32_t subprofileMenuLastActionMs_ = 0;

  bool subprofileChordLatched_ = false;
  uint32_t subprofileChordStartMs_ = 0;

  bool lastBtn1Physical_ = false;
  bool lastBtn3Physical_ = false;
  bool lastBtn4Physical_ = false;
};