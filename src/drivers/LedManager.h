#pragma once

#include <Adafruit_NeoPixel.h>

#include "core/ControllerState.h"
#include "core/EventBus.h"

class LedManager {
public:
  LedManager();
  bool begin();
  void handleEvent(const Event& event);
  void update(uint32_t nowMs, const ControllerState& state);
  void setDemoFlash(uint32_t color);

private:
  uint32_t wheel(uint8_t pos) const;
  void clear();
  void fillStrip(Adafruit_NeoPixel& strip, uint32_t color);
  void showSolid(uint32_t centerColor, uint32_t edgeColor);
  void showDpad(const ControllerState& state);
  void showDemoScene(const ControllerState& state, uint32_t nowMs);
  void showBoot(uint32_t nowMs);
  void showResetArming(const ControllerState& state);
  void showImuBalance(const ControllerState& state, uint32_t nowMs);

  uint32_t computeCenterBalanceColor(float tiltMag) const;
  uint32_t computeOuterBalanceColor(float influence, float tiltMag) const;
  float computeOuterAngleRad(uint16_t index) const;

  Adafruit_NeoPixel centerRing_;
  Adafruit_NeoPixel outerEdge_;
  bool ready_ = false;
  uint32_t transientCenterColor_ = 0;
  uint32_t transientEdgeColor_ = 0;
  uint32_t transientUntilMs_ = 0;
};
