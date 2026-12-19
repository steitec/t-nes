// t-NES: what the menus contain (GPL-3.0)
#include "MenuModel.h"

std::vector<MenuItem> gameMenu(bool underTBoot) {
  std::vector<MenuItem> m = {MenuItem::Continue, MenuItem::SaveState, MenuItem::LoadState, MenuItem::Volume,
                             MenuItem::Keys,     MenuItem::Reset,     MenuItem::GameList,  MenuItem::PowerOff};
  if (underTBoot) {
    m.push_back(MenuItem::BackToTBoot);
  }
  return m;
}

std::vector<SettingsItem> settingsMenu(bool underTBoot) {
  if (underTBoot) {
    return {SettingsItem::Keys, SettingsItem::Volume, SettingsItem::Display, SettingsItem::Back};
  }
  return {SettingsItem::Keys,  SettingsItem::Volume,  SettingsItem::Display,
          SettingsItem::Sleep, SettingsItem::KbLight, SettingsItem::Back};
}

const char *menuLabel(MenuItem m) {
  switch (m) {
  case MenuItem::Continue: return "Continue";
  case MenuItem::SaveState: return "Save state";
  case MenuItem::LoadState: return "Load state";
  case MenuItem::Volume: return "Volume";
  case MenuItem::Keys: return "Key mapping";
  case MenuItem::Reset: return "Reset";
  case MenuItem::GameList: return "Game list";
  case MenuItem::PowerOff: return "Power off";
  case MenuItem::BackToTBoot: return "Back to T-Boot";
  case MenuItem::Settings: return "Settings";
  }
  return "";
}

const char *settingsLabel(SettingsItem s) {
  switch (s) {
  case SettingsItem::Keys: return "Key mapping";
  case SettingsItem::Volume: return "Volume";
  case SettingsItem::Display: return "Display";
  case SettingsItem::Sleep: return "Sleep after";
  case SettingsItem::KbLight: return "Keyboard light";
  case SettingsItem::Back: return "Back";
  }
  return "";
}
