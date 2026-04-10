#include "EventBus.h"

bool EventBus::push(const Event& event) {
  if (count_ >= EVENT_BUS_CAPACITY) {
    return false;
  }
  queue_[tail_] = event;
  tail_ = (tail_ + 1) % EVENT_BUS_CAPACITY;
  ++count_;
  return true;
}

bool EventBus::pop(Event& event) {
  if (count_ == 0) {
    return false;
  }
  event = queue_[head_];
  head_ = (head_ + 1) % EVENT_BUS_CAPACITY;
  --count_;
  return true;
}

void EventBus::clear() {
  head_ = 0;
  tail_ = 0;
  count_ = 0;
}

size_t EventBus::size() const {
  return count_;
}

bool EventBus::isEmpty() const {
  return count_ == 0;
}
