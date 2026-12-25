// Filters the bounces of a mechanical button. No Arduino dependency.
#pragma once

#include <cstdint>

class Debouncer {
 public:
  explicit Debouncer(uint32_t delayMs) : delayMs_(delayMs) {}

  // Takes the level at power-up as the reference, so that a button already
  // held down at that moment does not count as a press.
  void begin(uint32_t now, bool pressed) {
    raw_ = stable_ = pressed;
    changedAt_ = now;
  }

  // Returns true once per press.
  bool update(uint32_t now, bool pressed) {
    if (pressed != raw_) {
      raw_ = pressed;
      changedAt_ = now;
    }
    if (raw_ == stable_ || now - changedAt_ < delayMs_) return false;
    stable_ = raw_;
    return stable_;
  }

 private:
  uint32_t delayMs_;
  uint32_t changedAt_ = 0;
  bool raw_ = false;
  bool stable_ = false;
};
