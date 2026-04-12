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

  uint32_t lerpColor(
      Adafruit_NeoPixel& strip,
      uint8_t r1, uint8_t g1, uint8_t b1,
      uint8_t r2, uint8_t g2, uint8_t b2,
      float t);

  void clearNoShow();
  void fillCenterNoShow(uint32_t color);
  void fillOuterNoShow(uint32_t color);
  void addOuterComet(int head, int tail, uint32_t color);
  void addCenterPulse(float strength, uint32_t color);
  void drawOuterShockwave(float progress, uint32_t color);
  void showDemoScene3Timed(uint32_t elapsedMs);

  uint32_t bleSubprofileColor() const;   // NEW

  Adafruit_NeoPixel centerRing_;
  Adafruit_NeoPixel outerEdge_;
  bool ready_ = false;
  uint32_t transientCenterColor_ = 0;
  uint32_t transientEdgeColor_ = 0;
  uint32_t transientUntilMs_ = 0;

  bool bleSubprofileMenuActive_ = false; // NEW
  uint8_t bleSubprofileSelection_ = 0;   // 0=balance,1=steering,2=hybrid
};