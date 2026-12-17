// Host tests: trackball pulses -> menu steps
#include "NavInput.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_two_pulses_one_step() {
  NavInput n;
  n.pulse(Nav::Down);
  TEST_ASSERT_EQUAL((int)Nav::None, (int)n.take());
  n.pulse(Nav::Down);
  TEST_ASSERT_EQUAL((int)Nav::Down, (int)n.take());
  TEST_ASSERT_EQUAL((int)Nav::None, (int)n.take());
}
void test_direction_change_resets() {
  NavInput n;
  n.pulse(Nav::Down);
  n.pulse(Nav::Up);
  TEST_ASSERT_EQUAL((int)Nav::None, (int)n.take());
}
void test_click() {
  NavInput n;
  n.click();
  TEST_ASSERT_EQUAL((int)Nav::Click, (int)n.take());
}
void test_queue_keeps_order_and_drops_oldest() {
  NavInput n;
  for (int i = 0; i < 10; i++) {
    n.click();
  }
  n.pulse(Nav::Left);
  n.pulse(Nav::Left);
  int clicks = 0;
  Nav last = Nav::None, v;
  while ((v = n.take()) != Nav::None) {
    if (v == Nav::Click) clicks++;
    last = v;
  }
  TEST_ASSERT_EQUAL(7, clicks); // 8 places: 7 clicks + the step
  TEST_ASSERT_EQUAL((int)Nav::Left, (int)last);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_two_pulses_one_step);
  RUN_TEST(test_direction_change_resets);
  RUN_TEST(test_click);
  RUN_TEST(test_queue_keeps_order_and_drops_oldest);
  return UNITY_END();
}
