// Host tests: battery RAM changes -> debounced write
#include "SramWatch.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_sram_debounce() {
  uint8_t s[16] = {};
  SramWatch w;
  w.reset(s, 16);
  TEST_ASSERT_FALSE(w.poll(s, 16, 0));
  s[3] = 1;
  TEST_ASSERT_FALSE(w.poll(s, 16, 100));
  TEST_ASSERT_TRUE(w.dirty());
  s[4] = 2;
  TEST_ASSERT_FALSE(w.poll(s, 16, 2000)); // changes again: timer restarts
  TEST_ASSERT_FALSE(w.poll(s, 16, 4999));
  TEST_ASSERT_TRUE(w.poll(s, 16, 5000));
  TEST_ASSERT_FALSE(w.dirty());
  TEST_ASSERT_FALSE(w.poll(s, 16, 9000));
}
void test_written_marks_clean() {
  uint8_t s[8] = {};
  SramWatch w;
  w.reset(s, 8);
  s[0] = 9;
  w.poll(s, 8, 10);
  TEST_ASSERT_TRUE(w.dirty());
  w.reset(s, 8); // written now (menu, power off)
  TEST_ASSERT_FALSE(w.dirty());
  TEST_ASSERT_FALSE(w.poll(s, 8, 10000));
}
void test_no_sram() {
  SramWatch w;
  w.reset(nullptr, 0);
  TEST_ASSERT_FALSE(w.poll(nullptr, 0, 100000));
  TEST_ASSERT_FALSE(w.dirty());
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_sram_debounce);
  RUN_TEST(test_written_marks_clean);
  RUN_TEST(test_no_sram);
  return UNITY_END();
}
