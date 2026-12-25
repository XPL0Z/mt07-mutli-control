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

  // Reverses a move in progress. At rest, goes to the opposite of the position
  // seen by the sensor, which may differ from the last request after a desync.
  void toggle(uint32_t now) {
    setTarget(now, state_ == PlateState::Moving ? !targetVisible_ : !magnet_);
  }

  // Asks for a given position. Does nothing if the plate is already there or on
  // its way, so a phone can safely send the same request twice.
  void setTarget(uint32_t now, bool visible) {
    const bool moving = state_ == PlateState::Moving;
    if (visible == targetVisible_ && (moving || visible == magnet_)) return;
    // After a desync, start from the real position to avoid a sudden jump.
    if (!moving) angle_ = magnet_ ? config_.visibleAngle : config_.hiddenAngle;
    targetVisible_ = visible;
    startMove(now);
  }

  void update(uint32_t now, bool magnetDetected) {
    magnet_ = magnetDetected;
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
  bool magnet_ = true;
  int angle_;
  uint32_t steppedAt_ = 0;
  uint32_t agreedAt_ = 0;
};
