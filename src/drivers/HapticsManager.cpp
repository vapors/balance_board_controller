#include "drivers/HapticsManager.h"

#include <Arduino.h>

#include "core/BoardConfig.h"

namespace {
struct MotorChannel {
  int pin;
  int channel;
};

MotorChannel motors[4] = {
    {BoardConfig::PIN_MOTOR_FL, 0},
    {BoardConfig::PIN_MOTOR_FR, 1},
    {BoardConfig::PIN_MOTOR_RL, 2},
    {BoardConfig::PIN_MOTOR_RR, 3},
};
} // namespace

bool HapticsManager::begin() {
  for (const auto& motor : motors) {
    ledcSetup(motor.channel, BoardConfig::MOTOR_PWM_FREQ, BoardConfig::MOTOR_PWM_RES);
    ledcAttachPin(motor.pin, motor.channel);
    ledcWrite(motor.channel, 0);
  }
  return true;
}

void HapticsManager::handleEvent(const Event& event) {
  switch (event.type) {
    case EventType::BUTTON_DOWN:
      demoPattern_ = 1;
      transientUntilMs_ = millis() + 90;
      break;
    case EventType::TOUCH_DOWN:
      demoPattern_ = 2;
      transientUntilMs_ = millis() + 120;
      break;
    case EventType::SHAKE:
      demoPattern_ = 3;
      transientUntilMs_ = millis() + 180;
      break;
    default:
      break;
  }
}

void HapticsManager::update(uint32_t nowMs, const ControllerState& state) {
  if (transientUntilMs_ > nowMs) {
    switch (demoPattern_) {
      case 1: writeAll(90, 90, 0, 0); return;
      case 2: writeAll(0, 0, 100, 100); return;
      case 3: writeAll(160, 160, 160, 160); return;
      default: break;
    }
  }

  if (state.mode == SystemMode::MODE_DEMO) {
    const uint8_t pulse = 40 + (sin(nowMs / 150.0f) + 1.0f) * 45;
    switch (state.demo.sceneIndex % 4) {
      case 0: writeAll(pulse, 0, pulse, 0); break;
      case 1: writeAll(0, pulse, 0, pulse); break;
      case 2: writeAll(pulse, pulse, pulse, pulse); break;
      case 3: writeAll(0, 0, pulse, pulse); break;
    }
    return;
  }

  writeAll(0, 0, 0, 0);
}

void HapticsManager::triggerDemoPulse(uint8_t patternIndex) {
  demoPattern_ = patternIndex;
  transientUntilMs_ = millis() + 220;
}

void HapticsManager::writeAll(uint8_t fl, uint8_t fr, uint8_t rl, uint8_t rr) {
  ledcWrite(motors[0].channel, fl);
  ledcWrite(motors[1].channel, fr);
  ledcWrite(motors[2].channel, rl);
  ledcWrite(motors[3].channel, rr);
}
