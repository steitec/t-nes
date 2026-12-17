// t-NES: names of the T-Deck keys and NES buttons for the screens (GPL-3.0)
#pragma once
#include "KeyMap.h"

const char *keyName(uint8_t keyNo);     // "W", "Enter", "Shift rechts", … ; "—" for KEY_NONE
const char *buttonName(NesButton b);    // "Hoch", "Runter", "Links", "Rechts", "B", "A", "Start", "Select"
