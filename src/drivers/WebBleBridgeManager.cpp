#include "drivers/WebBleBridgeManager.h"

#include "core/BoardConfig.h"

namespace {

class CommandCallbacks : public NimBLECharacteristicCallbacks {
public:
  explicit CommandCallbacks(WebBleBridgeManager* owner) : owner_(owner) {}

  void onWrite(NimBLECharacteristic* characteristic, NimBLEConnInfo& connInfo) override {
    (void)connInfo;
    if (!owner_ || !characteristic) return;

    const std::string value = characteristic->getValue();
    owner_->handleCommand(value);
  }

private:
  WebBleBridgeManager* owner_;
};

}  // namespace

bool WebBleBridgeManager::begin(EventBus& eventBus) {
  eventBus_ = &eventBus;

  // IMPORTANT:
  // Reuse ONLY the server created by the BLE gamepad library.
  // Do NOT create a second server here.
  server_ = NimBLEDevice::getServer();
  if (!server_) {
    Serial.println("[WebBleBridge] No existing NimBLE server found; bridge not started.");
    ready_ = false;
    return false;
  }

  service_ = server_->createService(BoardConfig::WEBBLE_SERVICE_UUID);
  if (!service_) {
    Serial.println("[WebBleBridge] Failed to create service.");
    ready_ = false;
    return false;
  }

  commandChar_ = service_->createCharacteristic(
      BoardConfig::WEBBLE_COMMAND_CHAR_UUID,
      NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);

  if (!commandChar_) {
    Serial.println("[WebBleBridge] Failed to create characteristic.");
    ready_ = false;
    return false;
  }

  commandChar_->setCallbacks(new CommandCallbacks(this));
  commandChar_->setValue("ready");
  service_->start();

  // Add this service UUID to the existing advertising payload.
  NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
  if (advertising) {
    advertising->addServiceUUID(BoardConfig::WEBBLE_SERVICE_UUID);
    advertising->start();
  }

  Serial.println("[WebBleBridge] Started.");
  ready_ = true;
  return true;
}

void WebBleBridgeManager::update(uint32_t nowMs) {
  (void)nowMs;
}

void WebBleBridgeManager::pushSimpleEvent(EventType type, int value) {
  if (!eventBus_) return;

  Event event;
  event.type = type;
  event.id = InputId::NONE;
  event.value = value;
  event.timestampMs = millis();
  eventBus_->push(event);
}

void WebBleBridgeManager::handleCommand(const std::string& value) {
  Serial.printf("[WebBleBridge] Command: %s\n", value.c_str());

  if (value == "hit") {
    pushSimpleEvent(EventType::WEBBLE_HIT, 0);
  } else if (value == "near") {
    pushSimpleEvent(EventType::WEBBLE_NEAR, 0);
  } else if (value == "miss") {
    pushSimpleEvent(EventType::WEBBLE_MISS, 0);
  } else if (value == "pulse") {
    pushSimpleEvent(EventType::WEBBLE_HIT, 0);
  }
}