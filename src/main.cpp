#include <Arduino.h>
#include <Wire.h>

#include "app/FeedbackManager.h"
#include "app/GameController.h"
#include "core/BoardConfig.h"
#include "core/ControllerState.h"
#include "core/EventBus.h"
#include "core/Scheduler.h"
#include "drivers/AudioManager.h"
#include "drivers/BleGamepadManager.h"
#include "drivers/ButtonManager.h"
#include "drivers/HapticsManager.h"
#include "drivers/IMUManager.h"
#include "drivers/LedManager.h"
#include "drivers/TouchManager.h"
#include "drivers/WebBleBridgeManager.h"

namespace {
EventBus gEventBus;
ControllerState gControllerState;

TouchManager gTouchManager;
ButtonManager gButtonManager;
IMUManager gImuManager;
LedManager gLedManager;
HapticsManager gHapticsManager;
AudioManager gAudioManager;
BleGamepadManager gBleGamepadManager;
WebBleBridgeManager gWebBleBridgeManager;
GameController gGameController;
FeedbackManager gFeedbackManager(gLedManager, gHapticsManager, gAudioManager);

PeriodicTask gTouchTask(BoardConfig::TOUCH_UPDATE_MS);
PeriodicTask gButtonTask(BoardConfig::BUTTON_UPDATE_MS);
PeriodicTask gImuTask(BoardConfig::IMU_UPDATE_MS);
PeriodicTask gLogicTask(BoardConfig::LOGIC_UPDATE_MS);
PeriodicTask gFeedbackTask(BoardConfig::LED_UPDATE_MS);
PeriodicTask gBleTask(BoardConfig::BLE_UPDATE_MS);
PeriodicTask gStatusTask(BoardConfig::STATUS_UPDATE_MS);

void drainEvents() {
  Event event;
  while (gEventBus.pop(event)) {
    gGameController.handleEvent(event, gControllerState);
    gFeedbackManager.handleEvent(event);
  }
}

const char* modeName(SystemMode mode) {
  switch (mode) {
    case SystemMode::MODE_BOOT: return "BOOT";
    case SystemMode::MODE_IDLE: return "IDLE";
    case SystemMode::MODE_BLE_GAMEPAD: return "BLE_GAMEPAD";
    case SystemMode::MODE_DEMO: return "DEMO";
    default: return "UNKNOWN";
  }
}

const char* outputModeName(ControllerOutputMode mode) {
  switch (mode) {
    case ControllerOutputMode::OUTPUT_LOCAL_ONLY: return "LOCAL";
    case ControllerOutputMode::OUTPUT_BLE_GAMEPAD: return "BLE";
    case ControllerOutputMode::OUTPUT_HYBRID: return "HYBRID";
    default: return "UNKNOWN";
  }
}

const char* profileName(RuntimeProfile profile) {
  switch (profile) {
    case RuntimeProfile::PROFILE_GAME: return "GAME";
    case RuntimeProfile::PROFILE_GAMEPAD: return "GAMEPAD";
    case RuntimeProfile::PROFILE_HYBRID: return "HYBRID";
    case RuntimeProfile::PROFILE_DEMO: return "DEMO";
    default: return "UNKNOWN";
  }
}

void printStatus(uint32_t nowMs) {
  Serial.printf(
      "[STATE] profile=%s mode=%s output=%s ble=%d touch=%d imu=%d dpad(U%d D%d L%d R%d C%d) btn(%d%d%d%d) pitch=%.1f roll=%.1f demoScene=%u heap=%u t=%lu\n",
      profileName(gControllerState.profile),
      modeName(gControllerState.mode),
      outputModeName(gControllerState.outputMode),
      gControllerState.ble.connected,
      gControllerState.touchHealthy,
      gControllerState.imu.healthy,
      gControllerState.dpad.up,
      gControllerState.dpad.down,
      gControllerState.dpad.left,
      gControllerState.dpad.right,
      gControllerState.dpad.center,
      gControllerState.buttons.b1,
      gControllerState.buttons.b2,
      gControllerState.buttons.b3,
      gControllerState.buttons.b4,
      gControllerState.imu.pitchDeg,
      gControllerState.imu.rollDeg,
      gControllerState.demo.sceneIndex,
      ESP.getFreeHeap(),
      static_cast<unsigned long>(nowMs));
}
} // namespace

void setup() {
  Serial.begin(115200);
  delay(400);
  Serial.println();
  Serial.println("Balance Board Controller Phase 2.2");
  Serial.println("Hold BTN1 + BTN2 together ~350ms to cycle profiles | Hold BTN3 + BTN4 for 3s to reset");
  Serial.println("In GamePad Mode: Hold BTN1 + BTN4 together ~350ms to enter control sub-menu  | Hold BTN3 & BTN4 to cycle sub-menu options");
  Serial.println("teal = balance tilt mode | orange = steering mode | purple = hybrid arcade mode");
  Serial.println("LED1 = center ring, LED2 = outer perimeter");

  Wire.begin(BoardConfig::PIN_I2C_SDA, BoardConfig::PIN_I2C_SCL);
  Wire.setClock(BoardConfig::I2C_CLOCK_HZ);
  delay(20);

  //gControllerState.touchHealthy = gTouchManager.begin(Wire, gEventBus);
  gButtonManager.begin(gEventBus);
  gControllerState.buttonsHealthy = true;
  gControllerState.imu.healthy = gImuManager.begin(Wire, gEventBus);
  gControllerState.ledsHealthy = gLedManager.begin();
  gControllerState.hapticsHealthy = gHapticsManager.begin();
  gControllerState.audioHealthy = gAudioManager.begin();
  gBleGamepadManager.begin(gEventBus, gControllerState);
  gGameController.begin(gControllerState, gEventBus);
  gWebBleBridgeManager.begin(gEventBus);


  const uint32_t nowMs = millis();
  //gTouchTask.reset(nowMs);
  gButtonTask.reset(nowMs);
  gImuTask.reset(nowMs);
  gLogicTask.reset(nowMs);
  gFeedbackTask.reset(nowMs);
  gBleTask.reset(nowMs);
  gStatusTask.reset(nowMs);
}

void loop() {
  const uint32_t nowMs = millis();

  //if (gTouchTask.ready(nowMs)) {
  //  gTouchManager.update(nowMs, gControllerState);
 // }
  if (gButtonTask.ready(nowMs)) {
    gButtonManager.update(nowMs, gControllerState);
  }
  if (gImuTask.ready(nowMs)) {
    gImuManager.update(nowMs, gControllerState);
  }

  drainEvents();

  if (gLogicTask.ready(nowMs)) {
    gGameController.update(nowMs, gControllerState);
  }

  if (gBleTask.ready(nowMs)) {
    gBleGamepadManager.update(nowMs, gControllerState);
      gWebBleBridgeManager.update(nowMs);
  }

  if (gFeedbackTask.ready(nowMs)) {
    gFeedbackManager.update(nowMs, gControllerState);
  }

  if (gStatusTask.ready(nowMs)) {
    printStatus(nowMs);
  }
}
