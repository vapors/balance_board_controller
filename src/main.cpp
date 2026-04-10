#include <Arduino.h>
#include <Wire.h>

#include "core/BoardConfig.h"
#include "core/ControllerState.h"
#include "core/EventBus.h"
#include "core/Scheduler.h"
#include "drivers/TouchManager.h"
#include "drivers/ButtonManager.h"
#include "drivers/IMUManager.h"
#include "drivers/LedManager.h"
#include "drivers/HapticsManager.h"
#include "drivers/AudioManager.h"
#include "app/FeedbackManager.h"
#include "app/GameController.h"

namespace {
EventBus gEventBus;
ControllerState gControllerState;

TouchManager gTouchManager;
ButtonManager gButtonManager;
IMUManager gImuManager;
LedManager gLedManager;
HapticsManager gHapticsManager;
AudioManager gAudioManager;
GameController gGameController;
FeedbackManager gFeedbackManager(gLedManager, gHapticsManager, gAudioManager);

PeriodicTask gTouchTask(BoardConfig::TOUCH_UPDATE_MS);
PeriodicTask gButtonTask(BoardConfig::BUTTON_UPDATE_MS);
PeriodicTask gImuTask(BoardConfig::IMU_UPDATE_MS);
PeriodicTask gLogicTask(BoardConfig::LOGIC_UPDATE_MS);
PeriodicTask gFeedbackTask(BoardConfig::LED_UPDATE_MS);
PeriodicTask gStatusPrintTask(1000);

void drainEvents() {
  Event event;
  while (gEventBus.pop(event)) {
    gGameController.handleEvent(event, gControllerState);
    gFeedbackManager.handleEvent(event);
  }
}

void printStatus(uint32_t nowMs) {
  Serial.printf(
      "[STATE] mode=%d touch=%d buttons=%d pitch=%.1f roll=%.1f dpad(U%d D%d L%d R%d C%d) btn(%d%d%d%d) heap=%u time=%lu\n",
      static_cast<int>(gControllerState.mode),
      gControllerState.touchHealthy,
      gControllerState.buttonsHealthy,
      gControllerState.imu.pitchDeg,
      gControllerState.imu.rollDeg,
      gControllerState.dpad.up,
      gControllerState.dpad.down,
      gControllerState.dpad.left,
      gControllerState.dpad.right,
      gControllerState.dpad.center,
      gControllerState.buttons.b1,
      gControllerState.buttons.b2,
      gControllerState.buttons.b3,
      gControllerState.buttons.b4,
      ESP.getFreeHeap(),
      static_cast<unsigned long>(nowMs));
}
} // namespace

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("Balance Board Controller Skeleton");

  Wire.begin(BoardConfig::PIN_I2C_SDA, BoardConfig::PIN_I2C_SCL);
  Wire.setClock(BoardConfig::I2C_CLOCK_HZ);
  delay(20);

  gControllerState.touchHealthy = gTouchManager.begin(Wire, gEventBus);
  gButtonManager.begin(gEventBus);
  gControllerState.buttonsHealthy = true;
  gControllerState.imu.healthy = gImuManager.begin(Wire, gEventBus);
  gControllerState.ledsHealthy = gLedManager.begin();
  gControllerState.hapticsHealthy = gHapticsManager.begin();
  gControllerState.audioHealthy = gAudioManager.begin();

  gGameController.begin(gControllerState);

  const uint32_t nowMs = millis();
  gTouchTask.reset(nowMs);
  gButtonTask.reset(nowMs);
  gImuTask.reset(nowMs);
  gLogicTask.reset(nowMs);
  gFeedbackTask.reset(nowMs);
  gStatusPrintTask.reset(nowMs);

  Serial.printf("Touch healthy: %d\n", gControllerState.touchHealthy);
  Serial.printf("IMU healthy: %d\n", gControllerState.imu.healthy);
  Serial.printf("LEDs healthy: %d\n", gControllerState.ledsHealthy);
  Serial.printf("Haptics healthy: %d\n", gControllerState.hapticsHealthy);
  Serial.printf("Audio healthy: %d\n", gControllerState.audioHealthy);
}

void loop() {
  const uint32_t nowMs = millis();

  if (gTouchTask.ready(nowMs)) {
    gTouchManager.update(nowMs, gControllerState);
  }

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

  if (gFeedbackTask.ready(nowMs)) {
    gFeedbackManager.update(nowMs, gControllerState);
  }

  if (gStatusPrintTask.ready(nowMs)) {
    printStatus(nowMs);
  }
}
