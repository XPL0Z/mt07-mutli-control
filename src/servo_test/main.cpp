// Interactive servo test: find the "visible" and "hidden" angles of the plate.
// The servo stays off until the first command, so nothing moves at power-up.

#include <Arduino.h>
#include <ESP32Servo.h>

constexpr int SERVO_PIN = 18;
constexpr int SERVO_FREQUENCY_HZ = 50;
constexpr int PULSE_MIN_US = 500;   // 0 degrees
constexpr int PULSE_MAX_US = 2500;  // 180 degrees

constexpr int ANGLE_MIN = 0;
constexpr int ANGLE_MAX = 180;
constexpr int ANGLE_START = 90;
constexpr int NUDGE_DEGREES = 5;
constexpr int STEP_DELAY_MS = 20;  // 1 degree per step: slow, easy to stop

Servo servo;
int currentAngle = ANGLE_START;
int visibleAngle = -1;
int hiddenAngle = -1;

void printHelp() {
  Serial.println();
  Serial.println("Servo test - type a command, then Enter:");
  Serial.println("  0-180  move slowly to that angle (start with 90)");
  Serial.println("  + / -  move by 5 degrees");
  Serial.println("  v      save the current angle as VISIBLE");
  Serial.println("  h      save the current angle as HIDDEN");
  Serial.println("  t      go to HIDDEN, then back to VISIBLE");
  Serial.println("  x      stop: switch the servo signal off");
  Serial.println("  ?      show this help");
}

// Returns false if the move was interrupted by a key press.
bool moveTo(int target) {
  target = constrain(target, ANGLE_MIN, ANGLE_MAX);

  if (!servo.attached()) {
    // The real position is unknown here: this first move is at full speed.
    servo.setPeriodHertz(SERVO_FREQUENCY_HZ);
    servo.attach(SERVO_PIN, PULSE_MIN_US, PULSE_MAX_US);
    servo.write(currentAngle);
    delay(500);
  }

  while (currentAngle != target) {
    if (Serial.available() > 0) {
      Serial.printf("Interrupted at %d degrees\n", currentAngle);
      return false;
    }
    currentAngle += (target > currentAngle) ? 1 : -1;
    servo.write(currentAngle);
    delay(STEP_DELAY_MS);
  }

  Serial.printf("Angle: %d degrees\n", currentAngle);
  return true;
}

void saveAngle(const char *name, int &slot) {
  if (!servo.attached()) {
    Serial.println("Move the servo first");
    return;
  }
  slot = currentAngle;
  Serial.printf("%s = %d degrees (write it down, it is lost at reset)\n", name, slot);
}

void testBothPositions() {
  if (visibleAngle < 0 || hiddenAngle < 0) {
    Serial.println("Save both positions first, with v and h");
    return;
  }
  if (moveTo(hiddenAngle)) {
    delay(1000);
    moveTo(visibleAngle);
  }
}

bool isAngle(const String &text) {
  if (text.isEmpty() || text.length() > 3) return false;
  for (const char c : text) {
    if (!isDigit(c)) return false;
  }
  return text.toInt() <= ANGLE_MAX;
}

void handleCommand(const String &command) {
  if (command == "+") {
    moveTo(currentAngle + NUDGE_DEGREES);
  } else if (command == "-") {
    moveTo(currentAngle - NUDGE_DEGREES);
  } else if (command == "v") {
    saveAngle("VISIBLE", visibleAngle);
  } else if (command == "h") {
    saveAngle("HIDDEN", hiddenAngle);
  } else if (command == "t") {
    testBothPositions();
  } else if (command == "x") {
    servo.detach();
    Serial.println("Servo signal off");
  } else if (command == "?") {
    printHelp();
  } else if (isAngle(command)) {
    moveTo(command.toInt());
  } else {
    Serial.println("Unknown command, type ? for help");
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  printHelp();
}

void loop() {
  if (Serial.available() == 0) return;

  String command = Serial.readStringUntil('\n');
  command.trim();
  if (!command.isEmpty()) handleCommand(command);
}
