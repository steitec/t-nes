// t-NES: when to write the battery RAM (GPL-3.0)
#include "SramWatch.h"
#include <cstring>

void SramWatch::reset(const uint8_t *sram, size_t n) {
  shadow.assign(sram, sram + (sram ? n : 0));
  pending = false;
}

bool SramWatch::poll(const uint8_t *sram, size_t n, uint32_t nowMs) {
  if (!sram || n == 0) {
    return false;
  }
  if (shadow.size() != n || memcmp(shadow.data(), sram, n) != 0) {
    shadow.assign(sram, sram + n);
    pending = true;
    changedMs = nowMs;
    return false;
  }
  if (pending && nowMs - changedMs >= QUIET_MS) {
    pending = false;
    return true;
  }
  return false;
}
