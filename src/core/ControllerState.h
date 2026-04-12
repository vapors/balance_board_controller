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
  bool healthy = false;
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
};

struct DemoState {
  bool active = false;
  uint8_t sceneIndex = 0;
  uint32_t sceneStartedMs = 0;
  uint8_t phase = 0;
  uint32_t phaseStartMs = 0;
};


struct BleState {
  bool enabled = false;
  bool connected = false;
  bool lastConnected = false;
};

struct ControllerState {
  SystemMode mode = SystemMode::MODE_BOOT;
  ControllerOutputMode outputMode = ControllerOutputMode::OUTPUT_HYBRID;
  RuntimeProfile profile = RuntimeProfile::PROFILE_GAME;

  DPadState dpad;
  ButtonState buttons;
  ImuState imu;
  DemoState demo;
  BleState ble;

  bool touchHealthy = false;
  bool buttonsHealthy = false;
  bool ledsHealthy = false;
  bool hapticsHealthy = false;
  bool audioHealthy = false;

  bool anyInputActive = false;
  uint32_t lastInputMs = 0;

  bool resetArmed = false;
  uint8_t resetHoldProgress = 0;
};
