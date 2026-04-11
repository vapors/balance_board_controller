#include "core/EventBus.h"

bool EventBus::push(const Event& event) {
  if (count_ >= EVENT_QUEUE_CAPACITY) {
    return false;
  }
  queue_[tail_] = event;
  tail_ = (tail_ + 1) % EVENT_QUEUE_CAPACITY;
  ++count_;
  return true;
}

bool EventBus::pop(Event& event) {
  if (count_ == 0) {
    return false;
  }
  event = queue_[head_];
  head_ = (head_ + 1) % EVENT_QUEUE_CAPACITY;
  --count_;
  return true;
}

bool EventBus::empty() const {
  return count_ == 0;
}

void EventBus::clear() {
  head_ = tail_ = count_ = 0;
}
