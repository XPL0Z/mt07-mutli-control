#pragma once

#include <PlateController.h>

constexpr int BUTTON_PIN = 4;  // to GND, internal pull-up
constexpr int LED_PIN = 2;     // through a 220 ohm resistor
constexpr int REED_PIN = 5;    // to GND, internal pull-up, closed near the magnet

constexpr uint32_t DEBOUNCE_MS = 30;
constexpr uint32_t BLINK_MS = 250;

// The phone joins this network, then opens http://plaque.local
// The password is in secrets.h, which is not committed.
constexpr const char *WIFI_NAME = "MT07-Plaque";
constexpr const char *HOST_NAME = "plaque";

// PLACEHOLDER ANGLES: replace them with the values found with the servo test
// before connecting the servo to the plate.
constexpr PlateConfig PLATE_CONFIG = {
    .visibleAngle = 20,
    .hiddenAngle = 110,
    .stepDelayMs = 20,
    .confirmTimeoutMs = 2000,
};
