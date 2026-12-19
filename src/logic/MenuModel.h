// t-NES: what the menus contain (GPL-3.0)
#pragma once
#include <cstdint>
#include <vector>

enum class MenuItem : uint8_t { Continue, SaveState, LoadState, Volume, Keys, Reset, GameList, PowerOff, BackToTBoot, // in-game
                                Settings };                                                                            // game list
std::vector<MenuItem> gameMenu(bool underTBoot); // BackToTBoot only under T-Boot

enum class SettingsItem : uint8_t { Keys, Volume, Display, Sleep, KbLight, Back };
std::vector<SettingsItem> settingsMenu(bool underTBoot); // Sleep and KbLight belong to T-Boot when under it

const char *menuLabel(MenuItem m);
const char *settingsLabel(SettingsItem s);
