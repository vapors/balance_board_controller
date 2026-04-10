#include "LedManager.h"
#include "../core/BoardConfig.h"

LedManager::LedManager()
  : strip1_(BoardConfig::LEDS_PER_STRIP, BoardConfig::PIN_LED1_DATA, NEO_GRB + NEO_KHZ800),
    strip2_(BoardConfig::LEDS_PER_STRIP, BoardConfig::PIN_LED2_DATA, NEO_GRB + NEO_KHZ800) {}

bool LedManager::begin() {
  strip1_.begin();
  strip2_.begin();
  strip1_.setBrightness(BoardConfig::LED_BRIGHTNESS);
  strip2_.setBrightness(BoardConfig::LED_BRIGHTNESS);
  clear();
  ready_ = true;
  return true;
}

void LedManager::update(uint32_t nowMs, const ControllerState& state) {
  if (!ready_) {
    return;
  }

  renderBase(state);
  renderFlash(nowMs);
  strip1_.show();
  strip2_.show();
}

void LedManager::handleEvent(const Event& event) {
  if (!ready_) {
    return;
  }

  if (event.type == EventType::TouchDown || event.type == EventType::ButtonDown || event.type == EventType::Shake) {
    flashColor_ = (event.type == EventType::Shake) ? strip1_.Color(255, 255, 255) : colorForInput(event.id);
    flashUntilMs_ = event.timestampMs + 120;
  }
}

void LedManager::clear() {
  strip1_.clear();
  strip2_.clear();
  strip1_.show();
  strip2_.show();
}

uint32_t LedManager::colorForInput(InputId id) const {
  switch (id) {
    case InputId::TouchUp: return strip1_.Color(255, 0, 0);
    case InputId::TouchDown: return strip1_.Color(0, 255, 0);
    case InputId::TouchLeft: return strip1_.Color(0, 0, 255);
    case InputId::TouchRight: return strip1_.Color(255, 255, 0);
    case InputId::TouchCenter: return strip1_.Color(0, 255, 255);
    case InputId::Button1: return strip1_.Color(255, 80, 0);
    case InputId::Button2: return strip1_.Color(255, 0, 255);
    case InputId::Button3: return strip1_.Color(80, 255, 80);
    case InputId::Button4: return strip1_.Color(80, 80, 255);
    default: return strip1_.Color(24, 24, 24);
  }
}

void LedManager::renderBase(const ControllerState& state) {
  uint32_t baseColor = strip1_.Color(4, 4, 10);

  if (state.mode == SystemMode::Menu) {
    baseColor = strip1_.Color(8, 8, 20);
  } else if (state.mode == SystemMode::Controller) {
    baseColor = strip1_.Color(4, 12, 8);
  } else if (state.mode == SystemMode::Game) {
    baseColor = strip1_.Color(12, 4, 4);
  }

  for (int i = 0; i < BoardConfig::LEDS_PER_STRIP; ++i) {
    strip1_.setPixelColor(i, baseColor);
    strip2_.setPixelColor(i, baseColor);
  }
}

void LedManager::renderFlash(uint32_t nowMs) {
  if (flashUntilMs_ <= nowMs) {
    return;
  }

  for (int i = 0; i < BoardConfig::LEDS_PER_STRIP; ++i) {
    strip1_.setPixelColor(i, flashColor_);
    strip2_.setPixelColor(i, flashColor_);
  }
}
