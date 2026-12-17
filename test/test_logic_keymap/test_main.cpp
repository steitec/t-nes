// Host tests: key mapping (defaults, reassign, NES bits, menu chord, NVS blob)
#include "KeyMap.h"
#include "KeyNames.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_defaults() {
  KeyMap m = KeyMap::defaults();
  TEST_ASSERT_EQUAL(1, m.key[(int)NesButton::Up]);
  TEST_ASSERT_EQUAL(3, m.key[(int)NesButton::Left]);
  TEST_ASSERT_EQUAL(8, m.key[(int)NesButton::Down]);
  TEST_ASSERT_EQUAL(9, m.key[(int)NesButton::Right]);
  TEST_ASSERT_EQUAL(34, m.key[(int)NesButton::B]);
  TEST_ASSERT_EQUAL(29, m.key[(int)NesButton::A]);
  TEST_ASSERT_EQUAL(24, m.key[(int)NesButton::Start]);
  TEST_ASSERT_EQUAL(17, m.key[(int)NesButton::Select]);
}
void test_nesbits_several_held() {
  KeyMap m = KeyMap::defaults();
  HeldKeys h = (1ull << 9) | (1ull << 34) | (1ull << 29); // D + K + L
  TEST_ASSERT_EQUAL_HEX8(0x80 | 0x02 | 0x01, m.nesBits(h));
  TEST_ASSERT_EQUAL_HEX8(0, m.nesBits(1ull << 0)); // Q: not mapped
}
void test_nesbits_all_buttons() {
  KeyMap m = KeyMap::defaults();
  HeldKeys h = (1ull << 1) | (1ull << 3) | (1ull << 8) | (1ull << 9) | (1ull << 34) |
               (1ull << 29) | (1ull << 24) | (1ull << 17);
  TEST_ASSERT_EQUAL_HEX8(0xFF, m.nesBits(h));
}
void test_assign_moves_key() {
  KeyMap m = KeyMap::defaults();
  m.assign(NesButton::A, 34); // K was B
  TEST_ASSERT_EQUAL(34, m.key[(int)NesButton::A]);
  TEST_ASSERT_EQUAL(KEY_NONE, m.key[(int)NesButton::B]);
  TEST_ASSERT_EQUAL_HEX8(0x01, m.nesBits(1ull << 34));
}
void test_assign_ignores_invalid_key() {
  KeyMap m = KeyMap::defaults();
  m.assign(NesButton::A, 35);
  TEST_ASSERT_EQUAL(29, m.key[(int)NesButton::A]);
}
void test_menu_chord_even_if_mapped() {
  KeyMap m = KeyMap::defaults();
  m.assign(NesButton::Start, KEY_ALT);
  TEST_ASSERT_TRUE(menuChord((1ull << KEY_ALT) | (1ull << KEY_BACKSPACE)));
  TEST_ASSERT_FALSE(menuChord(1ull << KEY_ALT));
}
void test_blob_roundtrip_and_reject() {
  KeyMap m = KeyMap::defaults();
  m.assign(NesButton::Select, 5);
  uint8_t b[8];
  m.toBlob(b);
  KeyMap n = KeyMap::defaults();
  TEST_ASSERT_TRUE(n.fromBlob(b, 8));
  TEST_ASSERT_EQUAL(5, n.key[(int)NesButton::Select]);
  uint8_t bad[8] = {1, 1, 3, 9, 34, 29, 24, 17}; // duplicate
  TEST_ASSERT_FALSE(n.fromBlob(bad, 8));
  TEST_ASSERT_EQUAL(5, n.key[(int)NesButton::Select]); // unchanged
  uint8_t range[8] = {40, 8, 3, 9, 34, 29, 24, 17};
  TEST_ASSERT_FALSE(n.fromBlob(range, 8));
  TEST_ASSERT_FALSE(n.fromBlob(b, 7));
}
void test_blob_accepts_unassigned() {
  KeyMap m = KeyMap::defaults();
  m.assign(NesButton::A, 34); // B becomes KEY_NONE
  uint8_t b[8];
  m.toBlob(b);
  KeyMap n = KeyMap::defaults();
  TEST_ASSERT_TRUE(n.fromBlob(b, 8));
  TEST_ASSERT_EQUAL(KEY_NONE, n.key[(int)NesButton::B]);
}
void test_names() {
  TEST_ASSERT_EQUAL_STRING("Enter", keyName(24));
  TEST_ASSERT_EQUAL_STRING("Shift rechts", keyName(17));
  TEST_ASSERT_EQUAL_STRING("Shift links", keyName(13));
  TEST_ASSERT_EQUAL_STRING("Leertaste", keyName(5));
  TEST_ASSERT_EQUAL_STRING("K", keyName(34));
  TEST_ASSERT_EQUAL_STRING("—", keyName(KEY_NONE));
  TEST_ASSERT_EQUAL_STRING("Select", buttonName(NesButton::Select));
  TEST_ASSERT_EQUAL_STRING("Hoch", buttonName(NesButton::Up));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_defaults);
  RUN_TEST(test_nesbits_several_held);
  RUN_TEST(test_nesbits_all_buttons);
  RUN_TEST(test_assign_moves_key);
  RUN_TEST(test_assign_ignores_invalid_key);
  RUN_TEST(test_menu_chord_even_if_mapped);
  RUN_TEST(test_blob_roundtrip_and_reject);
  RUN_TEST(test_blob_accepts_unassigned);
  RUN_TEST(test_names);
  return UNITY_END();
}
