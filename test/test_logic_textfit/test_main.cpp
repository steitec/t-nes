// Host tests: UTF-8 text cut to a number of columns
#include "TextFit.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_fit() {
  TEST_ASSERT_EQUAL_STRING("Zelda", fitText("Zelda", 38).c_str());
  TEST_ASSERT_EQUAL_STRING("Legend of…", fitText("Legend of Zelda", 10).c_str());
  TEST_ASSERT_EQUAL(5u, utf8Columns("Größe"));
  TEST_ASSERT_EQUAL_STRING("Größ…", fitText("Größenwahn", 5).c_str());
}
void test_exact_length_not_cut() {
  TEST_ASSERT_EQUAL_STRING("Tetris", fitText("Tetris", 6).c_str());
  TEST_ASSERT_EQUAL_STRING("", fitText("Tetris", 0).c_str());
}
void test_decode() {
  std::vector<uint32_t> cps = utf8Decode("aä…");
  TEST_ASSERT_EQUAL(3, (int)cps.size());
  TEST_ASSERT_EQUAL_HEX32('a', cps[0]);
  TEST_ASSERT_EQUAL_HEX32(0xE4, cps[1]);
  TEST_ASSERT_EQUAL_HEX32(0x2026, cps[2]);
  cps = utf8Decode("\xFF" "b"); // broken byte: '?'
  TEST_ASSERT_EQUAL_HEX32('?', cps[0]);
  TEST_ASSERT_EQUAL_HEX32('b', cps[1]);
}

void test_wrap() {
  auto l = wrapText("Für t-NES wird die T-Keyboard-Firmware benötigt: github.com/steitec/t-keyboard", 40);
  TEST_ASSERT_EQUAL(2, (int)l.size());
  TEST_ASSERT_EQUAL_STRING("Für t-NES wird die T-Keyboard-Firmware", l[0].c_str());
  TEST_ASSERT_EQUAL_STRING("benötigt: github.com/steitec/t-keyboard", l[1].c_str());
  // a word longer than the line is split hard
  l = wrapText("abcdefghij xy", 4);
  TEST_ASSERT_EQUAL(4, (int)l.size());
  TEST_ASSERT_EQUAL_STRING("abcd", l[0].c_str());
  TEST_ASSERT_EQUAL_STRING("ij", l[2].c_str());
  TEST_ASSERT_EQUAL_STRING("xy", l[3].c_str());
  TEST_ASSERT_EQUAL(0, (int)wrapText("", 10).size());
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_fit);
  RUN_TEST(test_exact_length_not_cut);
  RUN_TEST(test_decode);
  RUN_TEST(test_wrap);
  return UNITY_END();
}
