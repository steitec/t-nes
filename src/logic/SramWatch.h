// t-NES: when to write the battery RAM (debounced) (GPL-3.0)
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

struct SramWatch {
  static constexpr uint32_t QUIET_MS = 3000; // write 3 s after the last change
  void reset(const uint8_t *sram, size_t n); // shadow = current, nothing pending
  // true once when changed and QUIET_MS passed without a further change; the shadow is then current
  bool poll(const uint8_t *sram, size_t n, uint32_t nowMs);
  bool dirty() const { return pending; }

private:
  std::vector<uint8_t> shadow;
  bool pending = false;
  uint32_t changedMs = 0;
};
