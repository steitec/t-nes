// t-NES: label of a save state slot (GPL-3.0)
#include "SlotLabel.h"
#include <cstdio>

std::string slotLabel(int slot, SlotState s, bool timeValid, int day, int month, int hour, int minute) {
  char buf[48];
  if (s == SlotState::Empty) {
    snprintf(buf, sizeof(buf), "Platz %d – leer", slot + 1);
  } else if (!timeValid) {
    snprintf(buf, sizeof(buf), "Platz %d – belegt", slot + 1);
  } else {
    snprintf(buf, sizeof(buf), "Platz %d – %02d.%02d. %02d:%02d", slot + 1, day, month, hour, minute);
  }
  return buf;
}
