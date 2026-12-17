// t-NES: label of a save state slot (GPL-3.0)
#pragma once
#include <cstdint>
#include <string>

enum class SlotState : uint8_t { Empty, Used };
// "Slot 2 - Dec 17 18:40" / "Slot 2 - used" / "Slot 2 - empty"; slot 0..3 shown as 1..4
std::string slotLabel(int slot, SlotState s, bool timeValid, int day, int month, int hour, int minute);
