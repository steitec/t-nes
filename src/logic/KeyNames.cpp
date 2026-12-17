// t-NES: names of the T-Deck keys and NES buttons (GPL-3.0)
#include "KeyNames.h"

static const char *const KEY_NAMES[KEY_COUNT] = {
    "Q", "W", "Sym", "A", "Alt", "Leertaste", "Mikro",          // col 0
    "E", "S", "D", "P", "X", "Z", "Shift links",                // col 1
    "R", "G", "T", "Shift rechts", "V", "C", "F",               // col 2
    "U", "H", "Y", "Enter", "B", "N", "J",                      // col 3
    "O", "L", "I", "Backspace", "$", "M", "K",                  // col 4
};

static const char *const BUTTON_NAMES[(int)NesButton::Count] = {
    "Hoch", "Runter", "Links", "Rechts", "B", "A", "Start", "Select"};

const char *keyName(uint8_t keyNo) {
  return keyNo < KEY_COUNT ? KEY_NAMES[keyNo] : "—";
}

const char *buttonName(NesButton b) {
  return b < NesButton::Count ? BUTTON_NAMES[(int)b] : "?";
}
