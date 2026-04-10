#pragma once

#include <Arduino.h>
#include "SystemMode.h"

struct DPadState {
  bool up = false;
  bool down = false;
  bool left = false;
  bool right = false;
  bool center = false;
};

struct ButtonState {
  bool b1 = false;
  bool b2 = false;
  bool b3 = false;
  bool b4 = false;
};

struct ImuState {
  float pitchDeg = 0.0f;
  float rollDeg = 0.0f;
  float yawDeg = 0.0f;
  float accelMag = 0.0f;
  float gyroMag = 0.0f;

  bool tiltedForward = false;
  bool tiltedBack = false;
  bool tiltedLeft = false;
  bool tiltedRight = false;
  bool shake = false;
  bool healthy = false;
};

struct ControllerState {
  DPadState dpad;
  ButtonState buttons;
  ImuState imu;

  SystemMode mode = SystemMode::Boot;
  bool touchHealthy = false;
  bool buttonsHealthy = false;
  bool ledsHealthy = false;
  bool hapticsHealthy = false;
  bool audioHealthy = false;
  bool anyInputActive = false;
  uint32_t lastInputMs = 0;
};
