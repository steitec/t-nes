// t-NES: settings in NVS (GPL-3.0)
// Namespace: under T-Boot the slot's own one (cleared by T-Boot's "clear data"), otherwise "tnes".
#pragma once
#include "KeyMap.h"
#include <TBootKeyboard.h>
#include <cstdint>

struct Settings {
  uint8_t volume = 6;   // 0..10
  uint8_t sleepMin = 5; // 0 (off), 1, 5, 10
  uint8_t kbLight = TBOOT_KB_LEVEL_DEFAULT;
  KeyMap keys = KeyMap::defaults();
};

Settings loadSettings();
void saveSettings(const Settings &s);
uint8_t effectiveSleepMin(const Settings &s); // under T-Boot: T-Boot's setting
uint8_t effectiveKbLight(const Settings &s);  // under T-Boot: T-Boot's setting
