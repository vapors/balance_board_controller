#pragma once

#include <Arduino.h>

constexpr size_t EVENT_BUS_CAPACITY = 32;

enum class EventType : uint8_t {
  None,
  TouchDown,
  TouchUp,
  ButtonDown,
  ButtonUp,
  TiltChanged,
  Shake,
  ModeChanged,
};

enum class InputId : uint8_t {
  None,
  TouchUp,
  TouchDown,
  TouchLeft,
  TouchRight,
  TouchCenter,
  Button1,
  Button2,
  Button3,
  Button4,
  TiltForward,
  TiltBack,
  TiltLeft,
  TiltRight,
};

struct Event {
  EventType type = EventType::None;
  InputId id = InputId::None;
  int32_t value = 0;
  uint32_t timestampMs = 0;
};

class EventBus {
public:
  bool push(const Event& event);
  bool pop(Event& event);
  void clear();
  size_t size() const;
  bool isEmpty() const;

private:
  Event queue_[EVENT_BUS_CAPACITY]{};
  size_t head_ = 0;
  size_t tail_ = 0;
  size_t count_ = 0;
};
