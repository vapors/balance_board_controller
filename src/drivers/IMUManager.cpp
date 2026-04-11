#include "drivers/IMUManager.h"

#include <math.h>

#include "core/BoardConfig.h"

namespace {
constexpr uint8_t kBnoAddresses[] = {0x4B, 0x4A};
}

bool IMUManager::begin(TwoWire& wire, EventBus& eventBus) {
  eventBus_ = &eventBus;
  healthy_ = false;
  for (uint8_t addr : kBnoAddresses) {
    if (bno_.begin_I2C(addr, &wire)) {
      healthy_ = true;
      break;
    }
  }
  if (!healthy_) {
    return false;
  }
  bno_.enableReport(SH2_ROTATION_VECTOR, 10000);
  bno_.enableReport(SH2_ACCELEROMETER, 20000);
  bno_.enableReport(SH2_GYROSCOPE_CALIBRATED, 20000);
  return true;
}

void IMUManager::update(uint32_t nowMs, ControllerState& state) {
  if (!healthy_) {
    state.imu.healthy = false;
    return;
  }

  sh2_SensorValue_t value;
  while (bno_.getSensorEvent(&value)) {
    switch (value.sensorId) {
      case SH2_ROTATION_VECTOR:
        updateEulerFromQuat(
            value.un.rotationVector.real,
            value.un.rotationVector.i,
            value.un.rotationVector.j,
            value.un.rotationVector.k,
            state);
        break;
      case SH2_ACCELEROMETER: {
        const float x = value.un.accelerometer.x;
        const float y = value.un.accelerometer.y;
        const float z = value.un.accelerometer.z;
        state.imu.accelMag = sqrtf(x * x + y * y + z * z);
        break;
      }
      case SH2_GYROSCOPE_CALIBRATED: {
        const float x = value.un.gyroscope.x;
        const float y = value.un.gyroscope.y;
        const float z = value.un.gyroscope.z;
        state.imu.gyroMag = sqrtf(x * x + y * y + z * z);
        const bool shake = state.imu.gyroMag > BoardConfig::SHAKE_GYRO_THRESHOLD;
        if (shake && !state.imu.shake) {
          Event event;
          event.type = EventType::SHAKE;
          event.timestampMs = nowMs;
          eventBus_->push(event);
          state.anyInputActive = true;
          state.lastInputMs = nowMs;
        }
        state.imu.shake = shake;
        break;
      }
      default:
        break;
    }
  }

  updateTiltFlags(state, nowMs);
  state.imu.healthy = healthy_;
}

void IMUManager::updateEulerFromQuat(float qr, float qi, float qj, float qk, ControllerState& state) {
  const float sinr_cosp = 2.0f * (qr * qi + qj * qk);
  const float cosr_cosp = 1.0f - 2.0f * (qi * qi + qj * qj);
  const float roll = atan2f(sinr_cosp, cosr_cosp);

  const float sinp = 2.0f * (qr * qj - qk * qi);
  float pitch = 0.0f;
  if (fabsf(sinp) >= 1.0f) {
    pitch = copysignf(PI / 2.0f, sinp);
  } else {
    pitch = asinf(sinp);
  }

  const float siny_cosp = 2.0f * (qr * qk + qi * qj);
  const float cosy_cosp = 1.0f - 2.0f * (qj * qj + qk * qk);
  const float yaw = atan2f(siny_cosp, cosy_cosp);

  state.imu.rollDeg = roll * 180.0f / PI;
  state.imu.pitchDeg = pitch * 180.0f / PI;
  state.imu.yawDeg = yaw * 180.0f / PI;
}

void IMUManager::updateTiltFlags(ControllerState& state, uint32_t nowMs) {
  state.imu.tiltedForward = state.imu.pitchDeg > BoardConfig::TILT_DEADZONE_DEG;
  state.imu.tiltedBack = state.imu.pitchDeg < -BoardConfig::TILT_DEADZONE_DEG;
  state.imu.tiltedRight = state.imu.rollDeg > BoardConfig::TILT_DEADZONE_DEG;
  state.imu.tiltedLeft = state.imu.rollDeg < -BoardConfig::TILT_DEADZONE_DEG;

  const bool changed = state.imu.tiltedForward != lastTiltForward_ ||
                       state.imu.tiltedBack != lastTiltBack_ ||
                       state.imu.tiltedLeft != lastTiltLeft_ ||
                       state.imu.tiltedRight != lastTiltRight_;

  if (changed) {
    Event event;
    event.type = EventType::TILT_CHANGED;
    event.timestampMs = nowMs;
    eventBus_->push(event);
    lastTiltForward_ = state.imu.tiltedForward;
    lastTiltBack_ = state.imu.tiltedBack;
    lastTiltLeft_ = state.imu.tiltedLeft;
    lastTiltRight_ = state.imu.tiltedRight;
  }
}
