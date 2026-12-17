// Host tests: save state slot labels
#include "SlotLabel.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_slot_label() {
  TEST_ASSERT_EQUAL_STRING("Slot 2 - Dec 17 18:40", slotLabel(1, SlotState::Used, true, 17, 12, 18, 40).c_str());
  TEST_ASSERT_EQUAL_STRING("Slot 1 - Jan 05 08:07", slotLabel(0, SlotState::Used, true, 5, 1, 8, 7).c_str());
  TEST_ASSERT_EQUAL_STRING("Slot 4 - used", slotLabel(3, SlotState::Used, false, 0, 0, 0, 0).c_str());
  TEST_ASSERT_EQUAL_STRING("Slot 3 - empty", slotLabel(2, SlotState::Empty, true, 1, 1, 0, 0).c_str());
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_slot_label);
  return UNITY_END();
}
