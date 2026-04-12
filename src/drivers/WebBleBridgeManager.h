#pragma once

#include <Arduino.h>
#include <NimBLEDevice.h>

#include "core/EventBus.h"

class WebBleBridgeManager {
public:
  bool begin(EventBus& eventBus);
  void update(uint32_t nowMs);
    void handleCommand(const std::string& value);
     void pushSimpleEvent(EventType type, int value = 0);



private:
  //void handleCommand(const std::string& value);
  //void pushSimpleEvent(EventType type, int value = 0);

  EventBus* eventBus_ = nullptr;
  NimBLEServer* server_ = nullptr;
  NimBLEService* service_ = nullptr;
  NimBLECharacteristic* commandChar_ = nullptr;
  bool ready_ = false;
};