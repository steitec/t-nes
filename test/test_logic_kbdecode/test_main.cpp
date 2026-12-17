// Host tests: keyboard firmware detection and decoding (events, raw, characters)
#include "KbDecode.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_detect() {
  TEST_ASSERT_TRUE(isTKeyboard(2, 0xC3, 0x02));
  TEST_ASSERT_TRUE(isTKeyboard(2, 0xC3, 0x01));
  TEST_ASSERT_FALSE(isTKeyboard(2, 0xC3, 0x00));
  TEST_ASSERT_FALSE(isTKeyboard(2, 0x00, 0x00)); // original firmware: no key
  TEST_ASSERT_FALSE(isTKeyboard(0, 0, 0));       // no keyboard
  uint8_t ok[5] = {0x02, 0, 0, 0, 0}, bad[5] = {0x61, 0xFF, 0xFF, 0xFF, 0xFF};
  TEST_ASSERT_TRUE(rawProbeOk(5, ok));
  TEST_ASSERT_FALSE(rawProbeOk(5, bad));
  TEST_ASSERT_FALSE(rawProbeOk(1, ok));
}
void test_events_press_release_several() {
  EventDecoder d;
  d.onEvent(1 + 1);
  d.onEvent(34 + 1);
  d.onEvent(29 + 1); // W, K, L pressed
  TEST_ASSERT_EQUAL_HEX64((1ull << 1) | (1ull << 34) | (1ull << 29), d.effective());
  d.onEvent(0x80 | (34 + 1)); // K released
  TEST_ASSERT_EQUAL_HEX64((1ull << 1) | (1ull << 29), d.effective());
}
void test_event_zero_and_out_of_range_ignored() {
  EventDecoder d;
  d.onEvent(0);
  d.onEvent(36); // key number 35 does not exist
  TEST_ASSERT_EQUAL_HEX64(0, d.effective());
  TEST_ASSERT_FALSE(d.resyncRequest);
}
void test_overflow_releases_all() {
  EventDecoder d;
  d.onEvent(2);
  d.onEvent(0x7F);
  TEST_ASSERT_EQUAL_HEX64(0, d.effective());
  TEST_ASSERT_TRUE(d.resyncRequest);
}
void test_release_all_silences_held_until_repressed() {
  EventDecoder d;
  d.onEvent(9 + 1); // D held while the menu opens
  d.releaseAll();
  TEST_ASSERT_EQUAL_HEX64(0, d.effective());
  d.onEvent(0x80 | (9 + 1));
  d.onEvent(9 + 1); // released and pressed again
  TEST_ASSERT_EQUAL_HEX64(1ull << 9, d.effective());
}
void test_raw() {
  uint8_t b[5] = {0x02, 0x04, 0, 0, 0x42}; // W(0,1) D(1,2) L(4,1) K(4,6)
  TEST_ASSERT_EQUAL_HEX64((1ull << 1) | (1ull << 9) | (1ull << 29) | (1ull << 34), rawToHeld(b));
  uint8_t c[5] = {'w', 0, 0, 0, 0};
  TEST_ASSERT_TRUE(rawLooksLikeChar(c));
  TEST_ASSERT_FALSE(rawLooksLikeChar(b));
}
void test_char_taps() {
  CharTaps t;
  t.onChar('d', 1000);
  TEST_ASSERT_EQUAL_HEX64(1ull << 9, t.held(1049));
  TEST_ASSERT_EQUAL_HEX64(0, t.held(1050));
  TEST_ASSERT_EQUAL(24, charToKey('\r'));
  TEST_ASSERT_EQUAL(3, charToKey('A'));
  TEST_ASSERT_EQUAL(31, charToKey(0x08));
  TEST_ASSERT_EQUAL(5, charToKey(' '));
  TEST_ASSERT_EQUAL(1, charToKey('1')); // Sym+W prints 1
  TEST_ASSERT_EQUAL(KEY_NONE, charToKey(0x01));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_detect);
  RUN_TEST(test_events_press_release_several);
  RUN_TEST(test_event_zero_and_out_of_range_ignored);
  RUN_TEST(test_overflow_releases_all);
  RUN_TEST(test_release_all_silences_held_until_repressed);
  RUN_TEST(test_raw);
  RUN_TEST(test_char_taps);
  return UNITY_END();
}
