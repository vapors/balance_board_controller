#include "drivers/LedManager.h"

#include <math.h>

#include "core/BoardConfig.h"

LedManager::LedManager()
    : centerRing_(BoardConfig::LED_CENTER_COUNT, BoardConfig::PIN_LED1_DATA, NEO_GRB + NEO_KHZ800),
      outerEdge_(BoardConfig::LED_EDGE_COUNT, BoardConfig::PIN_LED2_DATA, NEO_GRB + NEO_KHZ800) {}

bool LedManager::begin() {
  centerRing_.begin();
  outerEdge_.begin();
  centerRing_.setBrightness(BoardConfig::LED_BRIGHTNESS);
  outerEdge_.setBrightness(BoardConfig::LED_BRIGHTNESS);
  clear();
  ready_ = true;
  return true;
}

void LedManager::handleEvent(const Event& event) {
  switch (event.type) {
    case EventType::BUTTON_DOWN:
      transientCenterColor_ = centerRing_.Color(255, 255, 255);
      transientEdgeColor_ = outerEdge_.Color(40, 40, 40);
      transientUntilMs_ = millis() + 100;
      break;
    case EventType::TOUCH_DOWN:
      transientCenterColor_ = centerRing_.Color(40, 110, 255);
      transientEdgeColor_ = outerEdge_.Color(0, 40, 80);
      transientUntilMs_ = millis() + 120;
      break;
    case EventType::SHAKE:
      transientCenterColor_ = centerRing_.Color(255, 30, 30);
      transientEdgeColor_ = outerEdge_.Color(255, 30, 30);
      transientUntilMs_ = millis() + 180;
      break;
    case EventType::PROFILE_CHANGED:
      switch (static_cast<RuntimeProfile>(event.value)) {
        case RuntimeProfile::PROFILE_GAME:
          transientCenterColor_ = centerRing_.Color(0, 160, 40);
          transientEdgeColor_ = outerEdge_.Color(0, 40, 10);
          break;
        case RuntimeProfile::PROFILE_GAMEPAD:
          transientCenterColor_ = centerRing_.Color(0, 80, 220);
          transientEdgeColor_ = outerEdge_.Color(0, 20, 90);
          break;
        case RuntimeProfile::PROFILE_HYBRID:
          transientCenterColor_ = centerRing_.Color(180, 0, 220);
          transientEdgeColor_ = outerEdge_.Color(40, 0, 80);
          break;
        case RuntimeProfile::PROFILE_DEMO:
          transientCenterColor_ = centerRing_.Color(255, 140, 0);
          transientEdgeColor_ = outerEdge_.Color(90, 20, 0);
          break;
      }
      transientUntilMs_ = millis() + 420;
      break;
    default:
      break;
  }
}

void LedManager::update(uint32_t nowMs, const ControllerState& state) {
  if (!ready_) {
    return;
  }

  if (state.resetArmed) {
    showResetArming(state);
    return;
  }

  if (transientUntilMs_ > nowMs) {
    showSolid(transientCenterColor_, transientEdgeColor_);
    return;
  }

  switch (state.mode) {
    case SystemMode::MODE_BOOT:
      showBoot(nowMs);
      break;
    case SystemMode::MODE_DEMO:
      showDemoScene(state, nowMs);
      break;
    case SystemMode::MODE_IDLE:
    case SystemMode::MODE_BLE_GAMEPAD:
    default:
      showImuBalance(state, nowMs);
      break;
  }
}

void LedManager::setDemoFlash(uint32_t color) {
  transientCenterColor_ = color;
  transientEdgeColor_ = color;
  transientUntilMs_ = millis() + 220;
}

uint32_t LedManager::wheel(uint8_t pos) const {
  pos = 255 - pos;
  if (pos < 85) return centerRing_.Color(255 - pos * 3, 0, pos * 3);
  if (pos < 170) {
    pos -= 85;
    return centerRing_.Color(0, pos * 3, 255 - pos * 3);
  }
  pos -= 170;
  return centerRing_.Color(pos * 3, 255 - pos * 3, 0);
}

void LedManager::clear() {
  centerRing_.clear();
  outerEdge_.clear();
  centerRing_.show();
  outerEdge_.show();
}

void LedManager::fillStrip(Adafruit_NeoPixel& strip, uint32_t color) {
  for (uint16_t i = 0; i < strip.numPixels(); ++i) {
    strip.setPixelColor(i, color);
  }
}

void LedManager::showSolid(uint32_t centerColor, uint32_t edgeColor) {
  fillStrip(centerRing_, centerColor);
  fillStrip(outerEdge_, edgeColor);
  centerRing_.show();
  outerEdge_.show();
}

void LedManager::showDpad(const ControllerState& state) {
  centerRing_.clear();
  outerEdge_.clear();
  const int segCenter = centerRing_.numPixels() / 5;
  const int segEdge = outerEdge_.numPixels() / 5;
  const bool active[5] = {state.dpad.up, state.dpad.down, state.dpad.left, state.dpad.right, state.dpad.center};
  const uint32_t colors[5] = {
      centerRing_.Color(255, 0, 0),
      centerRing_.Color(0, 255, 0),
      centerRing_.Color(0, 0, 255),
      centerRing_.Color(255, 220, 0),
      centerRing_.Color(220, 0, 255),
  };

  for (int s = 0; s < 5; ++s) {
    if (!active[s]) continue;

    const int centerStart = s * segCenter;
    const int centerEnd = (s == 4) ? centerRing_.numPixels() : centerStart + segCenter;
    for (int i = centerStart; i < centerEnd; ++i) {
      centerRing_.setPixelColor(i, colors[s]);
    }

    const int edgeStart = s * segEdge;
    const int edgeEnd = (s == 4) ? outerEdge_.numPixels() : edgeStart + segEdge;
    for (int i = edgeStart; i < edgeEnd; ++i) {
      outerEdge_.setPixelColor(i, colors[s]);
    }
  }

  centerRing_.show();
  outerEdge_.show();
}

void LedManager::showBoot(uint32_t nowMs) {
  const uint8_t pulse = 8 + static_cast<uint8_t>((sinf(nowMs / 280.0f) + 1.0f) * 22.0f);
  showSolid(centerRing_.Color(pulse, pulse, pulse), outerEdge_.Color(0, 0, pulse));
}

void LedManager::showResetArming(const ControllerState& state) {
  const uint8_t red = state.resetHoldProgress;
  showSolid(centerRing_.Color(red, 0, 0), outerEdge_.Color(red, 0, 0));
}

uint32_t LedManager::computeCenterBalanceColor(float tiltMag) const {
  tiltMag = constrain(tiltMag, 0.0f, 1.0f);

  uint8_t r = 0, g = 0, b = 0;
  if (tiltMag < 0.5f) {
    const float t = tiltMag / 0.5f;
    r = static_cast<uint8_t>(128.0f * t);
    g = static_cast<uint8_t>(255.0f * (1.0f - t));
    b = static_cast<uint8_t>(128.0f * t);
  } else {
    const float t = (tiltMag - 0.5f) / 0.5f;
    r = static_cast<uint8_t>(128.0f + 127.0f * t);
    g = 0;
    b = static_cast<uint8_t>(128.0f * (1.0f - t));
  }
  return centerRing_.Color(r, g, b);
}

uint32_t LedManager::computeOuterBalanceColor(float influence, float tiltMag) const {
  influence = constrain(influence, -1.0f, 1.0f);
  float s = fabsf(influence) * constrain(tiltMag, 0.0f, 1.0f);
  s = constrain(s, 0.0f, 1.0f);

  uint8_t r = 0, g = 255, b = 0;

  if (influence >= 0.0f) {
    if (s < 0.33f) {
      const float t = s / 0.33f;
      r = static_cast<uint8_t>(255.0f * t);
      g = 255;
      b = 0;
    } else if (s < 0.66f) {
      const float t = (s - 0.33f) / 0.33f;
      r = 255;
      g = static_cast<uint8_t>(255.0f - 90.0f * t);
      b = 0;
    } else {
      const float t = (s - 0.66f) / 0.34f;
      r = 255;
      g = static_cast<uint8_t>(165.0f * (1.0f - t));
      b = 0;
    }
  } else {
    r = 0;
    g = static_cast<uint8_t>(255.0f * (1.0f - 0.5f * s));
    b = static_cast<uint8_t>(255.0f * s);
  }

  return outerEdge_.Color(r, g, b);
}

float LedManager::computeOuterAngleRad(uint16_t index) const {
  const float base = (2.0f * PI * static_cast<float>(index)) / static_cast<float>(outerEdge_.numPixels());
  return base + BoardConfig::LED_OUTER_ANGLE_OFFSET_DEG * PI / 180.0f;
}

void LedManager::showImuBalance(const ControllerState& state, uint32_t nowMs) {
  (void)nowMs;

  if (!state.imu.healthy) {
    showSolid(centerRing_.Color(20, 0, 0), outerEdge_.Color(6, 0, 14));
    return;
  }

  const float normPitch = constrain(state.imu.pitchDeg / BoardConfig::LED_PITCH_VIS_MAX_DEG, -1.0f, 1.0f);
  const float normRoll = constrain(state.imu.rollDeg / BoardConfig::LED_ROLL_VIS_MAX_DEG, -1.0f, 1.0f);

  const float tx = normRoll;
  const float ty = normPitch;
  float tiltMag = sqrtf(tx * tx + ty * ty);
  tiltMag = constrain(tiltMag, 0.0f, 1.0f);

  const uint32_t centerColor = computeCenterBalanceColor(tiltMag);
  fillStrip(centerRing_, centerColor);

  for (uint16_t i = 0; i < outerEdge_.numPixels(); ++i) {
    const float a = computeOuterAngleRad(i);
    const float lx = cosf(a);
    const float ly = sinf(a);
    const float influence = -(lx * tx + ly * ty);
    outerEdge_.setPixelColor(i, computeOuterBalanceColor(influence, tiltMag));
  }

  if (state.dpad.up || state.dpad.down || state.dpad.left || state.dpad.right || state.dpad.center) {
    // event-capable overlay in non-demo modes: let active d-pad illuminate on top of balance map
    const int segEdge = outerEdge_.numPixels() / 5;
    const bool active[5] = {state.dpad.up, state.dpad.down, state.dpad.left, state.dpad.right, state.dpad.center};
    const uint32_t colors[5] = {
        outerEdge_.Color(255, 80, 80),
        outerEdge_.Color(80, 255, 80),
        outerEdge_.Color(80, 80, 255),
        outerEdge_.Color(255, 220, 80),
        outerEdge_.Color(220, 80, 255),
    };
    for (int s = 0; s < 5; ++s) {
      if (!active[s]) continue;
      const int edgeStart = s * segEdge;
      const int edgeEnd = (s == 4) ? outerEdge_.numPixels() : edgeStart + segEdge;
      for (int i = edgeStart; i < edgeEnd; ++i) {
        outerEdge_.setPixelColor(i, colors[s]);
      }
    }
  }

  centerRing_.show();
  outerEdge_.show();
}

void LedManager::showDemoScene(const ControllerState& state, uint32_t nowMs) {
  switch (state.demo.sceneIndex % 4) {
    case 0: {
      for (uint16_t i = 0; i < centerRing_.numPixels(); ++i) {
        centerRing_.setPixelColor(i, wheel((i * 5 + (nowMs / 8)) & 255));
      }
      for (uint16_t i = 0; i < outerEdge_.numPixels(); ++i) {
        outerEdge_.setPixelColor(i, wheel((i * 7 + 80 + (nowMs / 10)) & 255));
      }
      centerRing_.show();
      outerEdge_.show();
      break;
    }
    case 1:
      showImuBalance(state, nowMs);
      break;
    case 2:
      showSolid(centerRing_.Color(0, 255, 200), outerEdge_.Color(255, 0, 180));
      break;
    case 3:
      showDpad(state);
      break;
  }
}
