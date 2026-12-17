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
  TEST_ASSERT_EQUAL(3, (int)settingsMenu(true).size()); // Keys, Volume, Back
  TEST_ASSERT_EQUAL(5, (int)settingsMenu(false).size());
  TEST_ASSERT_EQUAL((int)SettingsItem::Back, (int)settingsMenu(false).back());
}
void test_labels() {
  TEST_ASSERT_EQUAL_STRING("Zurück zu T-Boot", menuLabel(MenuItem::BackToTBoot));
  TEST_ASSERT_EQUAL_STRING("Spielstand laden", menuLabel(MenuItem::LoadState));
  TEST_ASSERT_EQUAL_STRING("Schlafen nach", settingsLabel(SettingsItem::Sleep));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_game_menu);
  RUN_TEST(test_settings_menu);
  RUN_TEST(test_labels);
  return UNITY_END();
}
