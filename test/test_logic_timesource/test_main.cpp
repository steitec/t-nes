// Host tests: where the time comes from
#include "TimeSource.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_time_valid() {
  TEST_ASSERT_FALSE(timeValid(1970));
  TEST_ASSERT_FALSE(timeValid(2025));
  TEST_ASSERT_TRUE(timeValid(2026));
}
void test_action() {
  TEST_ASSERT_EQUAL((int)ClockAction::UseSystemTime, (int)clockAction(true, true, true, true));
  TEST_ASSERT_EQUAL((int)ClockAction::TryWifi, (int)clockAction(false, true, true, true));
  TEST_ASSERT_EQUAL((int)ClockAction::NoTime, (int)clockAction(false, true, false, true)); // WiFi off in T-Boot
  TEST_ASSERT_EQUAL((int)ClockAction::NoTime, (int)clockAction(false, true, true, false)); // no credentials
  TEST_ASSERT_EQUAL((int)ClockAction::NoTime, (int)clockAction(false, false, true, true)); // standalone
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_time_valid);
  RUN_TEST(test_action);
  return UNITY_END();
}
