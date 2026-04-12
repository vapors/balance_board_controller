#pragma once

#include <Arduino.h>
#include <math.h>

#include "core/BoardConfig.h"

namespace TiltMapping {

inline float clampSignedUnit(float x) {
  if (x > 1.0f) return 1.0f;
  if (x < -1.0f) return -1.0f;
  return x;
}

inline float applySignedDeadzone(float value, float deadzone) {
  const float mag = fabsf(value);
  if (mag <= deadzone) {
    return 0.0f;
  }

  const float sign = (value < 0.0f) ? -1.0f : 1.0f;
  const float remapped = (mag - deadzone) / (1.0f - deadzone);
  return sign * constrain(remapped, 0.0f, 1.0f);
}

inline float easeSignedQuadratic(float value) {
  const float sign = (value < 0.0f) ? -1.0f : 1.0f;
  const float mag = fabsf(value);
  return sign * mag * mag;
}

inline float normalizePitch(float pitchDeg) {
  const float normalized = pitchDeg / BoardConfig::TILT_PITCH_MAX_DEG;
  const float clamped = clampSignedUnit(normalized);
  const float dz = BoardConfig::TILT_PITCH_DEADZONE_DEG / BoardConfig::TILT_PITCH_MAX_DEG;
  return easeSignedQuadratic(applySignedDeadzone(clamped, dz));
}

inline float normalizeRoll(float rollDeg) {
  const float normalized = rollDeg / BoardConfig::TILT_ROLL_MAX_DEG;
  const float clamped = clampSignedUnit(normalized);
  const float dz = BoardConfig::TILT_ROLL_DEADZONE_DEG / BoardConfig::TILT_ROLL_MAX_DEG;
  return easeSignedQuadratic(applySignedDeadzone(clamped, dz));
}

inline float scaleSigned(float value, float gain) {
  return clampSignedUnit(value * gain);
}

inline int16_t normalizedToBleAxis(float normalized) {
  normalized = clampSignedUnit(normalized);
  return static_cast<int16_t>((normalized + 1.0f) * 16383.5f);
}

}  // namespace TiltMapping