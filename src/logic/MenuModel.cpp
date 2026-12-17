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
    return {SettingsItem::Keys, SettingsItem::Volume, SettingsItem::Back};
  }
  return {SettingsItem::Keys, SettingsItem::Volume, SettingsItem::Sleep, SettingsItem::KbLight, SettingsItem::Back};
}

const char *menuLabel(MenuItem m) {
  switch (m) {
  case MenuItem::Continue: return "Weiter";
  case MenuItem::SaveState: return "Spielstand speichern";
  case MenuItem::LoadState: return "Spielstand laden";
  case MenuItem::Volume: return "Lautstärke";
  case MenuItem::Keys: return "Tastenbelegung";
  case MenuItem::Reset: return "Reset";
  case MenuItem::GameList: return "Spieleliste";
  case MenuItem::PowerOff: return "Ausschalten";
  case MenuItem::BackToTBoot: return "Zurück zu T-Boot";
  case MenuItem::Settings: return "Einstellungen";
  }
  return "";
}

const char *settingsLabel(SettingsItem s) {
  switch (s) {
  case SettingsItem::Keys: return "Tastenbelegung";
  case SettingsItem::Volume: return "Lautstärke";
  case SettingsItem::Sleep: return "Schlafen nach";
  case SettingsItem::KbLight: return "Tastaturlicht";
  case SettingsItem::Back: return "Zurück";
  }
  return "";
}
