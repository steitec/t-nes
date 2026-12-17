// Host tests: file names for battery saves, save states and temporary files
#include "Paths.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_extension() {
  TEST_ASSERT_EQUAL_STRING("/sd/nes/zelda.sav", savPath("/sd/nes/zelda.nes").c_str());
  TEST_ASSERT_EQUAL_STRING("/sd/nes/zelda.sav.bak", savBakPath("/sd/nes/zelda.nes").c_str());
  TEST_ASSERT_EQUAL_STRING("/sd/nes/Super Mario.ss3", statePath("/sd/nes/Super Mario.NES", 3).c_str());
  TEST_ASSERT_EQUAL_STRING("", statePath("/sd/nes/a.nes", 4).c_str());
  TEST_ASSERT_EQUAL_STRING("", statePath("/sd/nes/a.nes", -1).c_str());
  TEST_ASSERT_EQUAL_STRING("/sd/n.es/rom.pal", replaceExtension("/sd/n.es/rom", ".pal").c_str());
  TEST_ASSERT_EQUAL_STRING("/sd/nes/a.b.sav", replaceExtension("/sd/nes/a.b.nes", ".sav").c_str());
  TEST_ASSERT_EQUAL_STRING("/sd/nes/a.sav.tmp", tmpPath("/sd/nes/a.sav").c_str());
}
void test_never_the_rom_itself() {
  const char *rom = "/sd/nes/Legend of Zelda, The (USA) (Rev 1).nes";
  TEST_ASSERT_EQUAL_STRING("/sd/nes/Legend of Zelda, The (USA) (Rev 1).sav", savPath(rom).c_str());
  for (int i = 0; i < 4; i++) {
    TEST_ASSERT_NOT_EQUAL(0, statePath(rom, i).compare(rom));
  }
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_extension);
  RUN_TEST(test_never_the_rom_itself);
  return UNITY_END();
}
