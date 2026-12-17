// t-NES: T-Deck keyboard firmware detection and decoding (GPL-3.0)
// Pure logic, no I2C. Protocol: ~/T-Keyboard_ESP32C3/docs/PROTOCOL.md
#pragma once
#include "KeyMap.h"
#include <cstdint>

enum class KbFirmware : uint8_t { TKeyboard, OriginalRaw, OriginalChars, None };

// reply to 0x08: n bytes read (0..2); T-Keyboard if n == 2, b0 == 0xC3, b1 >= 1
bool isTKeyboard(int n, uint8_t b0, uint8_t b1);
// raw-mode probe (as in t-doom): 5 bytes read and no byte with bit 7 set
bool rawProbeOk(int n, const uint8_t b[5]);

struct EventDecoder {
  HeldKeys held = 0;
  HeldKeys ignored = 0;        // held across releaseAll(): silent until pressed again
  bool resyncRequest = false;  // set on 0x7F: the caller sends 0x07 again
  void onEvent(uint8_t ev);    // 0 ignored; 0x7F releases everything
  void releaseAll();
  HeldKeys effective() const { return held & ~ignored; }
};

HeldKeys rawToHeld(const uint8_t b[5]);    // bit (col * 7 + row)
bool rawLooksLikeChar(const uint8_t b[5]); // old firmware sending ASCII instead of columns

// character mode (no release): key number of a character, KEY_NONE if unknown
uint8_t charToKey(uint8_t ch);

struct CharTaps { // each character holds its key for TAP_MS
  static constexpr uint32_t TAP_MS = 50;
  void onChar(uint8_t ch, uint32_t nowMs);
  HeldKeys held(uint32_t nowMs) const;
  void clear() { key = KEY_NONE; }

private:
  uint8_t key = KEY_NONE;
  uint32_t since = 0;
};
