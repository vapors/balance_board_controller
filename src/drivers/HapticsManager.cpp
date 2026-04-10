#include "HapticsManager.h"
#include "../core/BoardConfig.h"

namespace {
const int kMotorPins[4] = {
  BoardConfig::PIN_MOTOR_FL,
  BoardConfig::PIN_MOTOR_FR,
  BoardConfig::PIN_MOTOR_RL,
  BoardConfig::PIN_MOTOR_RR,
};
const int kMotorChannels[4] = {0, 1, 2, 3};
}

bool HapticsManager::begin() {
  for (uint8_t i = 0; i < 4; ++i) {
    ledcSetup(kMotorChannels[i], BoardConfig::MOTOR_PWM_FREQ, BoardConfig::MOTOR_PWM_RES);
    ledcAttachPin(kMotorPins[i], kMotorChannels[i]);
    ledcWrite(kMotorChannels[i], 0);
  }
  ready_ = true;
  return true;
}

void HapticsManager::update(uint32_t nowMs, const ControllerState& /*state*/) {
  if (!ready_) {
    return;
  }

  if (pulseUntilMs_ > nowMs) {
    for (uint8_t i = 0; i < 4; ++i) {
      setMotor(i, (pulseMask_ & (1U << i)) ? intensity_ : 0);
    }
  } else {
    stopAll();
  }
}

void HapticsManager::handleEvent(const Event& event) {
  if (!ready_) {
    return;
  }

  switch (event.id) {
    case InputId::TouchLeft: pulseMask(0b0101, 180, event.timestampMs + 90); break;
    case InputId::TouchRight: pulseMask(0b1010, 180, event.timestampMs + 90); break;
    case InputId::TouchUp: pulseMask(0b0011, 160, event.timestampMs + 80); break;
    case InputId::TouchDown: pulseMask(0b1100, 160, event.timestampMs + 80); break;
    case InputId::TouchCenter: pulseMask(0b1111, 120, event.timestampMs + 70); break;
    default:
      if (event.type == EventType::Shake) {
        pulseMask(0b1111, 200, event.timestampMs + 140);
      }
      break;
  }
}

void HapticsManager::stopAll() {
  for (uint8_t i = 0; i < 4; ++i) {
    setMotor(i, 0);
  }
  pulseMask_ = 0;
  intensity_ = 0;
  pulseUntilMs_ = 0;
}

void HapticsManager::setMotor(uint8_t index, uint8_t value) {
  if (index >= 4) {
    return;
  }
  ledcWrite(kMotorChannels[index], value);
}

void HapticsManager::pulseMask(uint8_t motorMask, uint8_t intensity, uint32_t untilMs) {
  pulseMask_ = motorMask;
  intensity_ = intensity;
  pulseUntilMs_ = untilMs;
}
