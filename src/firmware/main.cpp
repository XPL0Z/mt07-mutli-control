// Plate firmware: the button toggles the plate, the reed sensor confirms its
// position and the LED shows the result. A phone can do the same over WiFi.

#include <Arduino.h>
#include <Debouncer.h>
#include <ESP32Servo.h>
#include <PlateController.h>

#include "config.h"
#include "servo_config.h"
#include "web.h"

Servo servo;
Debouncer button(DEBOUNCE_MS);
PlateController plate(PLATE_CONFIG);

bool isButtonPressed() { return digitalRead(BUTTON_PIN) == LOW; }
bool isMagnetDetected() { return digitalRead(REED_PIN) == LOW; }

const char *stateName(PlateState state) {
  switch (state) {
    case PlateState::Moving: return "MOVING";
    case PlateState::Visible: return "VISIBLE";
    case PlateState::Hidden: return "HIDDEN";
    case PlateState::Jammed: return "JAMMED (free the plate, then press the button)";
  }
  return "?";
}

void updateServo() {
  if (!plate.servoEnabled()) {
    if (servo.attached()) servo.detach();
    return;
  }

  static int writtenAngle = -1;
  const bool wasAttached = servo.attached();
  if (!wasAttached) {
    servo.setPeriodHertz(SERVO_FREQUENCY_HZ);
    servo.attach(SERVO_PIN, PULSE_MIN_US, PULSE_MAX_US);
  }
  if (!wasAttached || plate.angle() != writtenAngle) {
    writtenAngle = plate.angle();
    servo.write(writtenAngle);
  }
}

// On: confirmed hidden. Off: visible or moving. Blinking: jammed.
void updateLed(uint32_t now) {
  const bool blink = plate.state() == PlateState::Jammed && (now / BLINK_MS) % 2 == 0;
  digitalWrite(LED_PIN, plate.state() == PlateState::Hidden || blink);
}

void logStateChange() {
  static PlateState logged = PlateState::Moving;
  if (plate.state() == logged) return;
  logged = plate.state();
  Serial.printf("Plate: %s\n", stateName(logged));
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(REED_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  delay(10);  // let the pull-ups settle

  Serial.println("Plate firmware: returning to VISIBLE");
  button.begin(millis(), isButtonPressed());
  plate.begin(millis());
  updateServo();
  webBegin();
}

void loop() {
  const uint32_t now = millis();
  if (button.update(now, isButtonPressed())) plate.toggle(now);
  bool visible;
  if (webTakeRequest(visible)) plate.setTarget(now, visible);

  const bool magnet = isMagnetDetected();
  plate.update(now, magnet);
  webPublish({plate.state(), plate.targetVisible(), magnet, plate.servoEnabled()});

  updateServo();
  updateLed(now);
  logStateChange();
  delay(1);
}
