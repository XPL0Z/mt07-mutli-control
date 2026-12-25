#include <Debouncer.h>
#include <PlateController.h>
#include <PlateStatus.h>
#include <unity.h>

constexpr PlateConfig CONFIG = {20, 110, 20, 2000};
constexpr uint32_t MOVE_MS = 90 * 20;

uint32_t now;

void setUp() { now = 0; }
void tearDown() {}

void run(PlateController &plate, uint32_t durationMs, bool magnet) {
  for (uint32_t i = 0; i < durationMs; i++) plate.update(++now, magnet);
}

void assertState(PlateState expected, const PlateController &plate) {
  TEST_ASSERT_EQUAL_INT(static_cast<int>(expected), static_cast<int>(plate.state()));
}

PlateController visiblePlate() {
  PlateController plate(CONFIG);
  plate.begin(now);
  run(plate, 1, true);
  assertState(PlateState::Visible, plate);
  return plate;
}

void test_starts_visible() {
  PlateController plate = visiblePlate();
  TEST_ASSERT_EQUAL_INT(20, plate.angle());
}

void test_toggle_hides_then_shows() {
  PlateController plate = visiblePlate();
  plate.toggle(now);
  run(plate, MOVE_MS - 1, false);
  assertState(PlateState::Moving, plate);
  run(plate, 2, false);
  assertState(PlateState::Hidden, plate);
  TEST_ASSERT_EQUAL_INT(110, plate.angle());
  plate.toggle(now);
  run(plate, MOVE_MS + 1, true);
  assertState(PlateState::Visible, plate);
  TEST_ASSERT_EQUAL_INT(20, plate.angle());
}

void test_toggle_during_move_reverses() {
  PlateController plate = visiblePlate();
  plate.toggle(now);
  run(plate, 200, true);
  TEST_ASSERT_EQUAL_INT(30, plate.angle());
  plate.toggle(now);
  run(plate, 201, true);
  assertState(PlateState::Visible, plate);
}

void test_jam_when_plate_does_not_leave() {
  PlateController plate = visiblePlate();
  plate.toggle(now);
  run(plate, MOVE_MS + 1999, true);
  TEST_ASSERT_TRUE(plate.servoEnabled());
  run(plate, 2, true);
  assertState(PlateState::Jammed, plate);
  TEST_ASSERT_FALSE(plate.servoEnabled());
}

void test_jam_at_startup_without_magnet() {
  PlateController plate(CONFIG);
  plate.begin(now);
  run(plate, 2001, false);
  assertState(PlateState::Jammed, plate);
}

void test_visible_state_recovers_without_a_press() {
  PlateController plate = visiblePlate();
  run(plate, 2001, false);
  assertState(PlateState::Jammed, plate);
  run(plate, 1, true);
  assertState(PlateState::Visible, plate);
  TEST_ASSERT_FALSE(plate.servoEnabled());
  run(plate, 2001, false);
  assertState(PlateState::Jammed, plate);
}

void test_hidden_state_recovers_and_servo_waits_for_a_press() {
  PlateController plate = visiblePlate();
  plate.toggle(now);
  run(plate, MOVE_MS + 2001, true);
  assertState(PlateState::Jammed, plate);
  run(plate, 1, false);
  assertState(PlateState::Hidden, plate);
  TEST_ASSERT_FALSE(plate.servoEnabled());
  plate.toggle(now);
  TEST_ASSERT_EQUAL_INT(110, plate.angle());
  TEST_ASSERT_TRUE(plate.servoEnabled());
  run(plate, MOVE_MS + 1, true);
  assertState(PlateState::Visible, plate);
}

void test_short_sensor_glitch_is_ignored() {
  PlateController plate = visiblePlate();
  run(plate, 1500, false);
  run(plate, 1, true);
  run(plate, 1500, false);
  assertState(PlateState::Visible, plate);
}

void test_millis_overflow() {
  now = UINT32_MAX - 500;
  PlateController plate = visiblePlate();
  plate.toggle(now);
  run(plate, MOVE_MS + 1, false);
  assertState(PlateState::Hidden, plate);
}

void test_set_target_is_idempotent() {
  PlateController plate = visiblePlate();
  plate.setTarget(now, true);
  assertState(PlateState::Visible, plate);
  plate.setTarget(now, false);
  run(plate, 200, true);
  plate.setTarget(now, false);
  run(plate, MOVE_MS - 199, false);
  assertState(PlateState::Hidden, plate);
}

void test_set_same_target_retries_after_a_jam() {
  PlateController plate = visiblePlate();
  run(plate, 2001, false);
  assertState(PlateState::Jammed, plate);
  plate.setTarget(now, true);
  TEST_ASSERT_TRUE(plate.servoEnabled());
  run(plate, MOVE_MS + 1, true);
  assertState(PlateState::Visible, plate);
}

void test_press_after_desync_follows_the_sensor() {
  PlateController plate = visiblePlate();
  run(plate, 2001, false);  // moved by hand to hidden
  plate.toggle(now);        // so the press must show the plate
  TEST_ASSERT_TRUE(plate.targetVisible());
  TEST_ASSERT_EQUAL_INT(110, plate.angle());
  run(plate, MOVE_MS + 1, true);
  assertState(PlateState::Visible, plate);
}

void test_press_after_failed_hide_retries_slowly() {
  PlateController plate = visiblePlate();
  plate.toggle(now);
  run(plate, MOVE_MS + 2001, true);
  assertState(PlateState::Jammed, plate);
  plate.toggle(now);
  TEST_ASSERT_FALSE(plate.targetVisible());
  TEST_ASSERT_EQUAL_INT(20, plate.angle());
  run(plate, MOVE_MS + 1, false);
  assertState(PlateState::Hidden, plate);
}

void test_status_json() {
  char json[PLATE_JSON_SIZE];
  plateStatusToJson({PlateState::Jammed, false, true, false}, json);
  TEST_ASSERT_EQUAL_STRING(
      "{\"state\":\"jammed\",\"targetVisible\":false,\"magnet\":true,\"servo\":false}", json);
}

void test_button_bounces_count_once() {
  Debouncer button(30);
  button.begin(0, false);
  int presses = 0;
  for (uint32_t t = 1; t < 400; t++) {
    const bool bouncing = t < 20 || (t >= 200 && t < 220);
    presses += button.update(t, bouncing ? t % 3 == 0 : t < 200);
  }
  TEST_ASSERT_EQUAL_INT(1, presses);
}

void test_button_held_at_startup_is_ignored() {
  Debouncer button(30);
  button.begin(0, true);
  for (uint32_t t = 1; t < 200; t++) TEST_ASSERT_FALSE(button.update(t, true));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_visible);
  RUN_TEST(test_toggle_hides_then_shows);
  RUN_TEST(test_toggle_during_move_reverses);
  RUN_TEST(test_jam_when_plate_does_not_leave);
  RUN_TEST(test_jam_at_startup_without_magnet);
  RUN_TEST(test_visible_state_recovers_without_a_press);
  RUN_TEST(test_hidden_state_recovers_and_servo_waits_for_a_press);
  RUN_TEST(test_short_sensor_glitch_is_ignored);
  RUN_TEST(test_millis_overflow);
  RUN_TEST(test_set_target_is_idempotent);
  RUN_TEST(test_set_same_target_retries_after_a_jam);
  RUN_TEST(test_press_after_desync_follows_the_sensor);
  RUN_TEST(test_press_after_failed_hide_retries_slowly);
  RUN_TEST(test_status_json);
  RUN_TEST(test_button_bounces_count_once);
  RUN_TEST(test_button_held_at_startup_is_ignored);
  return UNITY_END();
}
