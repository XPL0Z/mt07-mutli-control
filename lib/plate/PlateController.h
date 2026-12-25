// Decides where the plate goes and whether it is jammed. No Arduino dependency.
#pragma once

#include <cstdint>

enum class PlateState { Moving, Visible, Hidden, Jammed };

struct PlateConfig {
  int visibleAngle;
  int hiddenAngle;
  uint32_t stepDelayMs;       // time per degree while moving
  uint32_t confirmTimeoutMs;  // how long the sensor may disagree before a jam
};

class PlateController {
 public:
  explicit PlateController(const PlateConfig &config)
      : config_(config), angle_(config.visibleAngle) {}

  // The plate always returns to the visible position at power-up.
  void begin(uint32_t now) {
    targetVisible_ = true;
    angle_ = config_.visibleAngle;
    startMove(now);
  }

  // Also works during a move (it reverses) and after a jam (it retries).
  void toggle(uint32_t now) {
    targetVisible_ = !targetVisible_;
    startMove(now);
  }

  // Asks for a given position. Repeating the current request does nothing, so
  // a phone can safely send it twice; after a jam it switches the servo on again.
  void setTarget(uint32_t now, bool visible) {
    if (visible == targetVisible_ && servoEnabled_) return;
    targetVisible_ = visible;
    startMove(now);
  }

  void update(uint32_t now, bool magnetDetected) {
    const int target = targetVisible_ ? config_.visibleAngle : config_.hiddenAngle;
    if (angle_ != target) {
      if (now - steppedAt_ >= config_.stepDelayMs) {
        angle_ += (target > angle_) ? 1 : -1;
        steppedAt_ = now;
      }
      agreedAt_ = now;
      return;
    }

    // The state also recovers from a jam here, as soon as the sensor agrees.
    if (magnetDetected == targetVisible_) {
      agreedAt_ = now;
      state_ = targetVisible_ ? PlateState::Visible : PlateState::Hidden;
    } else if (now - agreedAt_ >= config_.confirmTimeoutMs) {
      state_ = PlateState::Jammed;
      servoEnabled_ = false;
    }
  }

  PlateState state() const { return state_; }
  int angle() const { return angle_; }
  bool targetVisible() const { return targetVisible_; }

  // The servo is released on a jam, so that it does not overheat by pushing. It
  // stays off until the next press, even if the state recovers, so that it never
  // restarts by itself while someone is freeing the plate.
  bool servoEnabled() const { return servoEnabled_; }

 private:
  void startMove(uint32_t now) {
    state_ = PlateState::Moving;
    servoEnabled_ = true;
    steppedAt_ = now;
    agreedAt_ = now;
  }

  PlateConfig config_;
  PlateState state_ = PlateState::Moving;
  bool targetVisible_ = true;
  bool servoEnabled_ = true;
  int angle_;
  uint32_t steppedAt_ = 0;
  uint32_t agreedAt_ = 0;
};
