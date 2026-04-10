#include "IMUManager.h"
#include <math.h>

namespace {
constexpr uint8_t kBnoAddresses[] = {0x4B, 0x4A};
constexpr float kTiltThresholdDeg = 12.0f;
constexpr float kShakeGyroThreshold = 3.5f;
}

bool IMUManager::begin(TwoWire& wire, EventBus& eventBus) {
  eventBus_ = &eventBus;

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
  state.imu.healthy = healthy_;
  if (!healthy_) {
    return;
  }

  sh2_SensorValue_t val{};
  while (bno_.getSensorEvent(&val)) {
    processReport(val, state);
  }

  updateDerivedState(nowMs, state);
  maybeEmitTiltChange(nowMs, state);
}

void IMUManager::processReport(const sh2_SensorValue_t& val, ControllerState& state) {
  switch (val.sensorId) {
    case SH2_ROTATION_VECTOR:
      qReal_ = val.un.rotationVector.real;
      qI_ = val.un.rotationVector.i;
      qJ_ = val.un.rotationVector.j;
      qK_ = val.un.rotationVector.k;
      break;

    case SH2_ACCELEROMETER: {
      const float x = val.un.accelerometer.x;
      const float y = val.un.accelerometer.y;
      const float z = val.un.accelerometer.z;
      state.imu.accelMag = sqrtf(x * x + y * y + z * z);
      break;
    }

    case SH2_GYROSCOPE_CALIBRATED: {
      const float x = val.un.gyroscope.x;
      const float y = val.un.gyroscope.y;
      const float z = val.un.gyroscope.z;
      state.imu.gyroMag = sqrtf(x * x + y * y + z * z);
      break;
    }

    default:
      break;
  }
}

void IMUManager::updateDerivedState(uint32_t /*nowMs*/, ControllerState& state) {
  const float sinr_cosp = 2.0f * (qReal_ * qI_ + qJ_ * qK_);
  const float cosr_cosp = 1.0f - 2.0f * (qI_ * qI_ + qJ_ * qJ_);
  const float roll = atan2f(sinr_cosp, cosr_cosp);

  const float sinp = 2.0f * (qReal_ * qJ_ - qK_ * qI_);
  float pitch = 0.0f;
  if (fabsf(sinp) >= 1.0f) {
    pitch = copysignf(PI / 2.0f, sinp);
  } else {
    pitch = asinf(sinp);
  }

  const float siny_cosp = 2.0f * (qReal_ * qK_ + qI_ * qJ_);
  const float cosy_cosp = 1.0f - 2.0f * (qJ_ * qJ_ + qK_ * qK_);
  const float yaw = atan2f(siny_cosp, cosy_cosp);

  state.imu.rollDeg = roll * 180.0f / PI;
  state.imu.pitchDeg = pitch * 180.0f / PI;
  state.imu.yawDeg = yaw * 180.0f / PI;

  state.imu.tiltedForward = state.imu.pitchDeg > kTiltThresholdDeg;
  state.imu.tiltedBack = state.imu.pitchDeg < -kTiltThresholdDeg;
  state.imu.tiltedRight = state.imu.rollDeg > kTiltThresholdDeg;
  state.imu.tiltedLeft = state.imu.rollDeg < -kTiltThresholdDeg;

  state.imu.shake = state.imu.gyroMag > kShakeGyroThreshold;
}

void IMUManager::maybeEmitTiltChange(uint32_t nowMs, const ControllerState& state) {
  if (eventBus_ == nullptr) {
    return;
  }

  auto emitTilt = [&](bool current, bool& previous, InputId id) {
    if (current != previous) {
      Event event;
      event.type = EventType::TiltChanged;
      event.id = id;
      event.value = current ? 1 : 0;
      event.timestampMs = nowMs;
      eventBus_->push(event);
      previous = current;
    }
  };

  emitTilt(state.imu.tiltedForward, lastTiltForward_, InputId::TiltForward);
  emitTilt(state.imu.tiltedBack, lastTiltBack_, InputId::TiltBack);
  emitTilt(state.imu.tiltedLeft, lastTiltLeft_, InputId::TiltLeft);
  emitTilt(state.imu.tiltedRight, lastTiltRight_, InputId::TiltRight);

  if (state.imu.shake && !lastShake_) {
    Event event;
    event.type = EventType::Shake;
    event.id = InputId::None;
    event.value = 1;
    event.timestampMs = nowMs;
    eventBus_->push(event);
  }
  lastShake_ = state.imu.shake;
}
