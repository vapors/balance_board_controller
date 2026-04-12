#pragma once

#include <Arduino.h>

constexpr size_t EVENT_QUEUE_CAPACITY = 48;

enum class EventType : uint8_t {
  NONE = 0,
  TOUCH_DOWN,
  TOUCH_UP,
  BUTTON_DOWN,
  BUTTON_UP,
  TILT_CHANGED,
  SHAKE,
  MODE_CHANGED,
  OUTPUT_MODE_CHANGED,
  PROFILE_CHANGED,
  BLE_CONNECTED,
  BLE_DISCONNECTED,
  DEMO_SCENE_CHANGED,
  BLE_SUBPROFILE_MENU_ENTER,
  BLE_SUBPROFILE_MENU_EXIT,
  BLE_SUBPROFILE_CHANGED,
  WEBBLE_HIT,
  WEBBLE_NEAR,
  WEBBLE_MISS,
};

enum class InputId : uint8_t {
  NONE = 0,
  TOUCH_UP,
  TOUCH_DOWN,
  TOUCH_LEFT,
  TOUCH_RIGHT,
  TOUCH_CENTER,
  BTN_1,
  BTN_2,
  BTN_3,
  BTN_4,
};

struct Event {
  EventType type = EventType::NONE;
  InputId id = InputId::NONE;
  int value = 0;
  uint32_t timestampMs = 0;
};

class EventBus {
public:
  bool push(const Event& event);
  bool pop(Event& event);
  bool empty() const;
  void clear();

private:
  Event queue_[EVENT_QUEUE_CAPACITY];
  size_t head_ = 0;
  size_t tail_ = 0;
  size_t count_ = 0;
};
