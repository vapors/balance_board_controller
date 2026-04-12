#include "drivers/LedManager.h"

#include <math.h>

#include "core/BoardConfig.h"

namespace {
static float clamp01(float x) {
  if (x < 0.0f) return 0.0f;
  if (x > 1.0f) return 1.0f;
  return x;
}

static uint8_t lerp8(uint8_t a, uint8_t b, float t) {
  t = clamp01(t);
  return static_cast<uint8_t>(a + (b - a) * t);
}
}  // namespace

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
    case EventType::BLE_SUBPROFILE_MENU_ENTER:
      bleSubprofileMenuActive_ = true;
      bleSubprofileSelection_ = static_cast<uint8_t>(event.value);
      transientCenterColor_ = bleSubprofileColor();
      transientEdgeColor_ = 0;
      transientUntilMs_ = millis() + 120;
      break;

    case EventType::BLE_SUBPROFILE_CHANGED:
      bleSubprofileSelection_ = static_cast<uint8_t>(event.value);
      transientCenterColor_ = bleSubprofileColor();
      transientEdgeColor_ = 0;
      transientUntilMs_ = millis() + 120;
      break;

    case EventType::BLE_SUBPROFILE_MENU_EXIT:
      bleSubprofileMenuActive_ = false;
      break;

    case EventType::BUTTON_DOWN:
      if (!bleSubprofileMenuActive_) {
        transientCenterColor_ = centerRing_.Color(255, 255, 255);
        transientEdgeColor_ = outerEdge_.Color(40, 40, 40);
        transientUntilMs_ = millis() + 100;
      }
      break;

    case EventType::TOUCH_DOWN:
      transientCenterColor_ = centerRing_.Color(40, 110, 255);
      transientEdgeColor_ = 0;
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
      transientUntilMs_ = millis() + 700;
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

  // While BLE subprofile menu is active, hold the selected color on the center ring.
  if (bleSubprofileMenuActive_) {
    fillStrip(centerRing_, bleSubprofileColor());
    fillStrip(outerEdge_, 0);
    centerRing_.show();
    outerEdge_.show();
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

uint32_t LedManager::bleSubprofileColor() const {
  switch (bleSubprofileSelection_) {
    case 0:  // BALANCE_BOARD
      return centerRing_.Color(0, 180, 60);
    case 1:  // STEERING_BOARD
      return centerRing_.Color(0, 90, 220);
    default: // HYBRID_TILT
      return centerRing_.Color(180, 0, 220);
  }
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
  const bool active[5] = {
      state.dpad.up,
      state.dpad.down,
      state.dpad.left,
      state.dpad.right,
      state.dpad.center};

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
    const int segCenter = centerRing_.numPixels() / 5;
    const bool active[5] = {
        state.dpad.up,
        state.dpad.down,
        state.dpad.left,
        state.dpad.right,
        state.dpad.center};

    const uint32_t colors[5] = {
        centerRing_.Color(255, 80, 80),
        centerRing_.Color(80, 255, 80),
        centerRing_.Color(80, 80, 255),
        centerRing_.Color(255, 220, 80),
        centerRing_.Color(255, 255, 255),
    };

    for (int s = 0; s < 5; ++s) {
      if (!active[s]) continue;
      const int centerStart = s * segCenter;
      const int centerEnd = (s == 4) ? centerRing_.numPixels() : centerStart + segCenter;
      for (int i = centerStart; i < centerEnd; ++i) {
        centerRing_.setPixelColor(i, colors[s]);
      }
    }
  }
  
  centerRing_.show();
  outerEdge_.show();
}

uint32_t LedManager::lerpColor(
    Adafruit_NeoPixel& strip,
    uint8_t r1, uint8_t g1, uint8_t b1,
    uint8_t r2, uint8_t g2, uint8_t b2,
    float t) {
  return strip.Color(
      lerp8(r1, r2, t),
      lerp8(g1, g2, t),
      lerp8(b1, b2, t));
}

void LedManager::clearNoShow() {
  centerRing_.clear();
  outerEdge_.clear();
}

void LedManager::fillCenterNoShow(uint32_t color) {
  for (uint16_t i = 0; i < centerRing_.numPixels(); ++i) {
    centerRing_.setPixelColor(i, color);
  }
}

void LedManager::fillOuterNoShow(uint32_t color) {
  for (uint16_t i = 0; i < outerEdge_.numPixels(); ++i) {
    outerEdge_.setPixelColor(i, color);
  }
}

void LedManager::addOuterComet(int head, int tail, uint32_t color) {
  const int n = outerEdge_.numPixels();
  for (int t = 0; t < tail; ++t) {
    int idx = head - t;
    while (idx < 0) idx += n;
    idx %= n;

    float fade = 1.0f - static_cast<float>(t) / static_cast<float>(tail);
    uint8_t r = static_cast<uint8_t>(((color >> 16) & 0xFF) * fade);
    uint8_t g = static_cast<uint8_t>(((color >> 8) & 0xFF) * fade);
    uint8_t b = static_cast<uint8_t>((color & 0xFF) * fade);

    outerEdge_.setPixelColor(idx, outerEdge_.Color(r, g, b));
  }
}

void LedManager::addCenterPulse(float strength, uint32_t color) {
  strength = clamp01(strength);
  uint8_t r = static_cast<uint8_t>(((color >> 16) & 0xFF) * strength);
  uint8_t g = static_cast<uint8_t>(((color >> 8) & 0xFF) * strength);
  uint8_t b = static_cast<uint8_t>((color & 0xFF) * strength);

  for (uint16_t i = 0; i < centerRing_.numPixels(); ++i) {
    centerRing_.setPixelColor(i, centerRing_.Color(r, g, b));
  }
}

void LedManager::drawOuterShockwave(float progress, uint32_t color) {
  progress = clamp01(progress);
  const int n = outerEdge_.numPixels();
  const int centerA = 0;
  const int centerB = n / 2;

  int radius = static_cast<int>(progress * (n / 2));
  int width = 10;

  for (int c = 0; c < 2; ++c) {
    int center = (c == 0) ? centerA : centerB;
    for (int w = -width; w <= width; ++w) {
      int idx1 = center + radius + w;
      int idx2 = center - radius + w;

      while (idx1 < 0) idx1 += n;
      while (idx2 < 0) idx2 += n;
      idx1 %= n;
      idx2 %= n;

      float fade = 1.0f - fabsf(static_cast<float>(w) / static_cast<float>(width));
      uint8_t r = static_cast<uint8_t>(((color >> 16) & 0xFF) * fade);
      uint8_t g = static_cast<uint8_t>(((color >> 8) & 0xFF) * fade);
      uint8_t b = static_cast<uint8_t>((color & 0xFF) * fade);

      outerEdge_.setPixelColor(idx1, outerEdge_.Color(r, g, b));
      outerEdge_.setPixelColor(idx2, outerEdge_.Color(r, g, b));
    }
  }
}

void LedManager::showDemoScene3Timed(uint32_t elapsedMs) {
  clearNoShow();

  if (elapsedMs < 7600) {
    float breath = 0.18f + 0.12f * (sinf(elapsedMs / 500.0f) * 0.5f + 0.5f);
    addCenterPulse(breath, centerRing_.Color(120, 20, 160));

    int head = (elapsedMs / 28) % outerEdge_.numPixels();
    addOuterComet(head, 40, outerEdge_.Color(30, 0, 80));
  } else if (elapsedMs < 18000) {
    uint32_t centerColor = lerpColor(centerRing_,
        140, 20, 180,
        0, 180, 255,
        0.5f + 0.5f * sinf(elapsedMs / 700.0f));
    fillCenterNoShow(centerColor);

    int n = outerEdge_.numPixels();
    int headA = (elapsedMs / 16) % n;
    int headB = (n - headA) % n;

    addOuterComet(headA, 55, outerEdge_.Color(180, 0, 255));
    addOuterComet(headB, 55, outerEdge_.Color(0, 160, 255));

    if (((elapsedMs / 120) % 6) == 0) {
      for (int i = 0; i < 10; ++i) {
        int idx = (headA + i * 17) % n;
        outerEdge_.setPixelColor(idx, outerEdge_.Color(255, 255, 255));
      }
    }
  } else if (elapsedMs < 22000) {
    float t = (elapsedMs - 18000) / 4000.0f;
    float pulse = 1.0f - t;

    fillCenterNoShow(centerRing_.Color(
        static_cast<uint8_t>(255 * pulse),
        static_cast<uint8_t>(255 * pulse),
        255));

    drawOuterShockwave(t, outerEdge_.Color(255, 255, 255));

    for (uint16_t i = 0; i < outerEdge_.numPixels(); ++i) {
      uint32_t prev = outerEdge_.getPixelColor(i);
      uint8_t r = (prev >> 16) & 0xFF;
      uint8_t g = (prev >> 8) & 0xFF;
      uint8_t b = prev & 0xFF;
      outerEdge_.setPixelColor(i, outerEdge_.Color(
          r,
          static_cast<uint8_t>(max((int)g, 100)),
          static_cast<uint8_t>(max((int)b, 180))));
    }
  } else if (elapsedMs < 29000) {
    for (uint16_t i = 0; i < centerRing_.numPixels(); ++i) {
      centerRing_.setPixelColor(i, wheel((i * 4 + elapsedMs / 12) & 255));
    }

    for (uint16_t i = 0; i < outerEdge_.numPixels(); ++i) {
      outerEdge_.setPixelColor(i, wheel((i * 2 + elapsedMs / 10) & 255));
    }
  } else if (elapsedMs < 31000) {
    float t = (elapsedMs - 29000) / 2000.0f;
    int n = outerEdge_.numPixels();
    int half = n / 2;

    fillCenterNoShow(centerRing_.Color(255, 120, 20));
    for (uint16_t i = 0; i < outerEdge_.numPixels(); ++i) {
      outerEdge_.setPixelColor(i, outerEdge_.Color(10, 0, 0));
    }

    int collapse = static_cast<int>((1.0f - fabsf(2.0f * t - 1.0f)) * half);

    for (int i = 0; i < 18; ++i) {
      int idx1 = (collapse + i) % n;
      int idx2 = (half - collapse + i + n) % n;
      outerEdge_.setPixelColor(idx1, outerEdge_.Color(255, 80, 0));
      outerEdge_.setPixelColor(idx2, outerEdge_.Color(255, 180, 0));
    }
  } else if (elapsedMs < 40000) {
    float breath = 0.4f + 0.2f * (sinf(elapsedMs / 800.0f) * 0.5f + 0.5f);
    addCenterPulse(breath, centerRing_.Color(0, 180, 220));

    int n = outerEdge_.numPixels();
    int scan = (elapsedMs / 10) % n;
    int quarter = n / 4;

    addOuterComet(scan, 45, outerEdge_.Color(0, 180, 255));
    addOuterComet((scan + quarter) % n, 45, outerEdge_.Color(255, 0, 180));
    addOuterComet((scan + 2 * quarter) % n, 45, outerEdge_.Color(0, 255, 180));
    addOuterComet((scan + 3 * quarter) % n, 45, outerEdge_.Color(255, 100, 0));
  } else {
    float t = clamp01((elapsedMs - 40000) / 3600.0f);

    uint32_t centerColor = lerpColor(centerRing_,
        255, 255, 255,
        255, 90, 0,
        t);
    fillCenterNoShow(centerColor);

    for (uint16_t i = 0; i < outerEdge_.numPixels(); ++i) {
      float phase = static_cast<float>(i) / static_cast<float>(outerEdge_.numPixels());
      float wave = 0.5f + 0.5f * sinf(phase * 12.0f * PI + elapsedMs / 80.0f);
      uint8_t r = static_cast<uint8_t>(255 * wave);
      uint8_t g = static_cast<uint8_t>(120 * (1.0f - t) + 40 * t);
      uint8_t b = static_cast<uint8_t>(40 * (1.0f - wave));
      outerEdge_.setPixelColor(i, outerEdge_.Color(r, g, b));
    }
  }

  centerRing_.show();
  outerEdge_.show();
}

void LedManager::showDemoScene(const ControllerState& state, uint32_t nowMs) {
  const uint32_t elapsedMs = nowMs - state.demo.sceneStartedMs;

  switch (state.demo.sceneIndex % 4) {
    case 0: {



      if (state.dpad.up || state.dpad.down || state.dpad.left || state.dpad.right || state.dpad.center) {
        const int segCenter = centerRing_.numPixels() / 5;
        const int segEdge = outerEdge_.numPixels() / 5;

        const bool active[5] = {
            state.dpad.up,
            state.dpad.down,
            state.dpad.left,
            state.dpad.right,
            state.dpad.center
        };

        const uint32_t centerColors[5] = {
            centerRing_.Color(255, 0, 0),     // up
            centerRing_.Color(0, 255, 0),     // down
            centerRing_.Color(0, 0, 255),     // left
            centerRing_.Color(255, 220, 0),   // right
            centerRing_.Color(255, 255, 255)  // center
        };

        const uint32_t edgeColors[5] = {
            outerEdge_.Color(255, 0, 0),
            outerEdge_.Color(0, 255, 0),
            outerEdge_.Color(0, 0, 255),
            outerEdge_.Color(255, 220, 0),
            outerEdge_.Color(255, 255, 255)
        };

        for (int s = 0; s < 5; ++s) {
          if (!active[s]) continue;

          const int cStart = s * segCenter;
          const int cEnd = (s == 4) ? centerRing_.numPixels() : cStart + segCenter;
          for (int i = cStart; i < cEnd; ++i) {
            centerRing_.setPixelColor(i, centerColors[s]);
          }

          const int eStart = s * segEdge;
          const int eEnd = (s == 4) ? outerEdge_.numPixels() : eStart + segEdge;
          for (int i = eStart; i < eEnd; ++i) {
            outerEdge_.setPixelColor(i, edgeColors[s]);
          }
        }
      }




      // LEDs only attract loop
      for (uint16_t i = 0; i < centerRing_.numPixels(); ++i) {
        centerRing_.setPixelColor(i, wheel((i * 6 + (nowMs / 10)) & 255));
      }

      for (uint16_t i = 0; i < outerEdge_.numPixels(); ++i) {
        uint8_t phase = static_cast<uint8_t>((i * 3 + nowMs / 6) & 255);
        outerEdge_.setPixelColor(i, wheel(phase));
      }

      int head = (nowMs / 12) % outerEdge_.numPixels();
      addOuterComet(head, 36, outerEdge_.Color(255, 255, 255));

      centerRing_.show();
      outerEdge_.show();
      break;
    }

    case 1:
      // IMU scene
      showImuBalance(state, nowMs);
      break;

    case 2: {
      // Haptics demo companion visuals
      clearNoShow();

      if (!state.imu.healthy) {
        fillCenterNoShow(centerRing_.Color(20, 0, 0));
        fillOuterNoShow(outerEdge_.Color(10, 0, 10));
        centerRing_.show();
        outerEdge_.show();
        break;
      }

      const float normPitch = constrain(state.imu.pitchDeg / BoardConfig::LED_PITCH_VIS_MAX_DEG, -1.0f, 1.0f);
      const float normRoll  = constrain(state.imu.rollDeg  / BoardConfig::LED_ROLL_VIS_MAX_DEG, -1.0f, 1.0f);

      float tiltMag = sqrtf(normPitch * normPitch + normRoll * normRoll);
      tiltMag = constrain(tiltMag, 0.0f, 1.0f);
      fillCenterNoShow(computeCenterBalanceColor(tiltMag));

      fillOuterNoShow(outerEdge_.Color(8, 8, 8));

      const int q = outerEdge_.numPixels() / 4;
      uint8_t front = static_cast<uint8_t>(255.0f * max(0.0f, normPitch));
      uint8_t rear  = static_cast<uint8_t>(255.0f * max(0.0f, -normPitch));
      uint8_t right = static_cast<uint8_t>(255.0f * max(0.0f, normRoll));
      uint8_t left  = static_cast<uint8_t>(255.0f * max(0.0f, -normRoll));

      for (int i = 0; i < q; ++i) {
        outerEdge_.setPixelColor(i, outerEdge_.Color(front, front / 3, 0));
      }
      for (int i = q; i < 2 * q; ++i) {
        outerEdge_.setPixelColor(i, outerEdge_.Color(right, 0, right / 2));
      }
      for (int i = 2 * q; i < 3 * q; ++i) {
        outerEdge_.setPixelColor(i, outerEdge_.Color(rear, rear / 4, rear / 4));
      }
      for (int i = 3 * q; i < outerEdge_.numPixels(); ++i) {
        outerEdge_.setPixelColor(i, outerEdge_.Color(0, left / 2, left));
      }

      centerRing_.show();
      outerEdge_.show();
      break;
    }

    case 3:
      // Full timed AV demo
      showDemoScene3Timed(elapsedMs);
      break;
  }
}