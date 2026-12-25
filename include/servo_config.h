// Servo settings shared by the firmware and the servo test, so that an angle
// found with the test means the same position in the firmware.
#pragma once

constexpr int SERVO_PIN = 18;
constexpr int SERVO_FREQUENCY_HZ = 50;
constexpr int PULSE_MIN_US = 500;   // 0 degrees
constexpr int PULSE_MAX_US = 2500;  // 180 degrees
