// Host tests: menu contents and labels
#include "MenuModel.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_game_menu() {
  auto t = gameMenu(true), s = gameMenu(false);
  TEST_ASSERT_EQUAL(9, (int)t.size());
  TEST_ASSERT_EQUAL((int)MenuItem::BackToTBoot, (int)t.back());
  TEST_ASSERT_EQUAL(8, (int)s.size());
  TEST_ASSERT_EQUAL((int)MenuItem::PowerOff, (int)s.back());
  TEST_ASSERT_EQUAL((int)MenuItem::Continue, (int)s.front());
}
void test_settings_menu() {
  TEST_ASSERT_EQUAL(4, (int)settingsMenu(true).size()); // Keys, Volume, Display, Back
  TEST_ASSERT_EQUAL((int)SettingsItem::Display, (int)settingsMenu(true)[2]);
  TEST_ASSERT_EQUAL(6, (int)settingsMenu(false).size());
  TEST_ASSERT_EQUAL((int)SettingsItem::Back, (int)settingsMenu(false).back());
}
void test_labels() {
  TEST_ASSERT_EQUAL_STRING("Back to T-Boot", menuLabel(MenuItem::BackToTBoot));
  TEST_ASSERT_EQUAL_STRING("Load state", menuLabel(MenuItem::LoadState));
  TEST_ASSERT_EQUAL_STRING("Display", settingsLabel(SettingsItem::Display));
  TEST_ASSERT_EQUAL_STRING("Sleep after", settingsLabel(SettingsItem::Sleep));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_game_menu);
  RUN_TEST(test_settings_menu);
  RUN_TEST(test_labels);
  return UNITY_END();
}
