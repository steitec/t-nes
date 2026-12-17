// Host tests: game list from the names in /nes/
#include "RomList.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_romlist() {
  auto l = buildRomList({"zelda.nes", ".hidden.nes", "Tetris.NES", "readme.txt", "zelda.sav",
                         "super_mario.nes",
                         "Ein sehr langer Name eines Spiels mit Überlänge und mehr.nes"});
  TEST_ASSERT_EQUAL(4, (int)l.size());
  TEST_ASSERT_EQUAL_STRING("Ein sehr langer Name eines Spiels mit…", l[0].display.c_str());
  TEST_ASSERT_EQUAL_STRING("super mario", l[1].display.c_str());
  TEST_ASSERT_EQUAL_STRING("Tetris.NES", l[2].file.c_str());
  TEST_ASSERT_EQUAL_STRING("zelda", l[3].display.c_str());
  TEST_ASSERT_EQUAL(0, (int)buildRomList({}).size());
}
void test_max_entries_and_bare_extension() {
  auto l = buildRomList({"a.nes", "b.nes", "c.nes", ".nes", "nes"}, 2);
  TEST_ASSERT_EQUAL(2, (int)l.size());
  TEST_ASSERT_EQUAL_STRING("a", l[0].display.c_str());
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_romlist);
  RUN_TEST(test_max_entries_and_bare_extension);
  return UNITY_END();
}
