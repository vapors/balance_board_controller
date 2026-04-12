#include "drivers/HapticsManager.h"

#include <Arduino.h>
#include <math.h>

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

// Demo tuning
constexpr float kTiltDeadzone = 0.12f;   // normalized deadzone
constexpr uint8_t kScene2MaxPwm = 180;   // main motor demo cap
constexpr uint8_t kScene3MaxPwm = 55;    // subtle AV support cap
}  // namespace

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
    case EventType::BLE_SUBPROFILE_MENU_ENTER:
      bleSubprofileMenuActive_ = true;
      writeAll(0, 0, 0, 0);
      break;

    case EventType::BLE_SUBPROFILE_MENU_EXIT:
      bleSubprofileMenuActive_ = false;
      writeAll(0, 0, 0, 0);
      break;

    case EventType::BLE_SUBPROFILE_CHANGED:
      // No haptic pulse for submenu changes.
      break;

    case EventType::BUTTON_DOWN:
      if (!bleSubprofileMenuActive_) {
        demoPattern_ = 1;
        transientUntilMs_ = millis() + 90;
      }
      break;

    case EventType::TOUCH_DOWN:
      demoPattern_ = 2;
      transientUntilMs_ = millis() + 120;
      break;

    case EventType::SHAKE:
      demoPattern_ = 3;
      transientUntilMs_ = millis() + 180;
      break;
    case EventType::WEBBLE_HIT:
      demoPattern_ = 3;
      transientUntilMs_ = millis() + 160;
      break;

    case EventType::WEBBLE_NEAR:
      demoPattern_ = 1;
      transientUntilMs_ = millis() + 90;
      break;

    case EventType::WEBBLE_MISS:
      demoPattern_ = 2;
      transientUntilMs_ = millis() + 120;
      break;
      
    default:
      break;
  }
}


uint8_t HapticsManager::applyDeadzoneAndEasing(float value01, float deadzone01, uint8_t maxOutput) {
  value01 = constrain(value01, 0.0f, 1.0f);

  if (value01 <= deadzone01) {
    return 0;
  }

  // Remap post-deadzone to 0..1
  float t = (value01 - deadzone01) / (1.0f - deadzone01);
  t = constrain(t, 0.0f, 1.0f);

  // Ease-in curve for smoother feel near center
  float eased = t * t;

  return static_cast<uint8_t>(eased * maxOutput);
}

void HapticsManager::update(uint32_t nowMs, const ControllerState& state) {
  // --------------------------------------------------
  // Short transient pulses from button/touch/shake events
  // --------------------------------------------------
  if (transientUntilMs_ > nowMs) {
    switch (demoPattern_) {
      case 1:
        writeAll(90, 90, 0, 0);
        return;

      case 2:
        writeAll(0, 0, 100, 100);
        return;

      case 3:
        writeAll(160, 160, 160, 160);
        return;

      default:
        break;
    }
  }

  // --------------------------------------------------
  // Demo mode scene-specific behavior
  // --------------------------------------------------
  if (state.mode == SystemMode::MODE_DEMO) {
    switch (state.demo.sceneIndex % 4) {
      case 0:
        // LEDs-only attract mode
        writeAll(0, 0, 0, 0);
        return;

      case 1:
        // IMU visual demo only
        writeAll(0, 0, 0, 0);
        return;

      case 2: {
        // Motor demo tied to IMU tilt
        if (!state.imu.healthy) {
          writeAll(0, 0, 0, 0);
          return;
        }

        const float normPitch = constrain(
            state.imu.pitchDeg / BoardConfig::LED_PITCH_VIS_MAX_DEG,
            -1.0f, 1.0f);

        const float normRoll = constrain(
            state.imu.rollDeg / BoardConfig::LED_ROLL_VIS_MAX_DEG,
            -1.0f, 1.0f);

        const float frontAmt = max(0.0f, normPitch);
        const float rearAmt  = max(0.0f, -normPitch);
        const float rightAmt = max(0.0f, normRoll);
        const float leftAmt  = max(0.0f, -normRoll);

        // Blend into corners
        const float flAmt = max(frontAmt, leftAmt);
        const float frAmt = max(frontAmt, rightAmt);
        const float rlAmt = max(rearAmt, leftAmt);
        const float rrAmt = max(rearAmt, rightAmt);

        const uint8_t fl = applyDeadzoneAndEasing(flAmt, kTiltDeadzone, kScene2MaxPwm);
        const uint8_t fr = applyDeadzoneAndEasing(frAmt, kTiltDeadzone, kScene2MaxPwm);
        const uint8_t rl = applyDeadzoneAndEasing(rlAmt, kTiltDeadzone, kScene2MaxPwm);
        const uint8_t rr = applyDeadzoneAndEasing(rrAmt, kTiltDeadzone, kScene2MaxPwm);

        writeAll(fl, fr, rl, rr);
        return;
      }

      case 3: {
        // Full AV demo: subtle support vibration
        const uint8_t pulse = static_cast<uint8_t>(
            10 + (sinf(nowMs / 180.0f) + 1.0f) * 0.5f * kScene3MaxPwm);
        writeAll(pulse, pulse, pulse, pulse);
        return;
      }

      default:
        break;
    }
  }

  // --------------------------------------------------
  // Non-demo modes: off by default
  // --------------------------------------------------
  writeAll(0, 0, 0, 0);
}

void HapticsManager::triggerDemoPulse(uint8_t patternIndex) {
  demoPattern_ = patternIndex;
  transientUntilMs_ = millis() + 120;
}

void HapticsManager::writeAll(uint8_t fl, uint8_t fr, uint8_t rl, uint8_t rr) {
  ledcWrite(motors[0].channel, fl);
  ledcWrite(motors[1].channel, fr);
  ledcWrite(motors[2].channel, rl);
  ledcWrite(motors[3].channel, rr);
}