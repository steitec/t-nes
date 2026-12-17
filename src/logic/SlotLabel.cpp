// t-NES: label of a save state slot (GPL-3.0)
#include "SlotLabel.h"
#include <cstdio>

std::string slotLabel(int slot, SlotState s, bool timeValid, int day, int month, int hour, int minute) {
  char buf[48];
  if (s == SlotState::Empty) {
    snprintf(buf, sizeof(buf), "Slot %d - empty", slot + 1);
  } else if (!timeValid) {
    snprintf(buf, sizeof(buf), "Slot %d - used", slot + 1);
  } else {
    static const char *months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    snprintf(buf, sizeof(buf), "Slot %d - %s %02d %02d:%02d", slot + 1, months[(month - 1) % 12], day, hour, minute);
  }
  return buf;
}
