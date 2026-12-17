// t-NES: label of a save state slot (GPL-3.0)
#pragma once
#include <cstdint>
#include <string>

enum class SlotState : uint8_t { Empty, Used };
// "Platz 2 – 17.12. 18:40" / "Platz 2 – belegt" / "Platz 2 – leer"; slot 0..3 shown as 1..4
std::string slotLabel(int slot, SlotState s, bool timeValid, int day, int month, int hour, int minute);
