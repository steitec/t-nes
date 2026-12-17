// t-NES: battery RAM (.sav) and save states (.ss0-.ss3) of the running game (GPL-3.0)
#pragma once
#include "SlotLabel.h"
#include <cstdint>
#include <ctime>
#include <string>

namespace SaveData {
void onGameLoaded();                 // reads <name>.sav into the battery RAM
void tick(uint32_t frame);           // every 30th frame: writes the .sav in the background 3 s after a change
bool flushSram();                    // writes now if changed (menu, reset, game list, sleep, power off, T-Boot)
bool saveState(int slot);            // the emulation must be paused
bool loadState(int slot);            // backs up .sav as .sav.bak first; writes the restored battery RAM
struct SlotInfo {
  SlotState state;
  bool timeValid;
  struct tm when;
};
SlotInfo slotInfo(int slot);
} // namespace SaveData
