// t-NES: T-Deck keys -> NES pad (GPL-3.0)
// Key numbers 0..34 as reported by the T-Keyboard firmware (col * 7 + row).
#pragma once
#include <cstddef>
#include <cstdint>

enum class NesButton : uint8_t { Up, Down, Left, Right, B, A, Start, Select, Count };

constexpr uint8_t KEY_COUNT = 35;
constexpr uint8_t KEY_NONE = 0xFF;
constexpr uint8_t KEY_ALT = 4;
constexpr uint8_t KEY_BACKSPACE = 31;

// nofrendo INP_PAD_* bits
constexpr uint8_t NES_A = 0x01, NES_B = 0x02, NES_SELECT = 0x04, NES_START = 0x08,
                  NES_UP = 0x10, NES_DOWN = 0x20, NES_LEFT = 0x40, NES_RIGHT = 0x80;

using HeldKeys = uint64_t; // bit n = key number n held

struct KeyMap {
  uint8_t key[(int)NesButton::Count]; // per NesButton, KEY_NONE = not assigned

  static KeyMap defaults();
  // takes the key away from any other button; keys >= KEY_COUNT are ignored
  void assign(NesButton b, uint8_t keyNo);
  uint8_t nesBits(HeldKeys held) const;
  // false (and unchanged) if n != 8, a key >= 35 (other than KEY_NONE) or a duplicate
  bool fromBlob(const uint8_t *p, size_t n);
  void toBlob(uint8_t out[8]) const;
};

// Alt and Backspace held: opens the menu, whatever the mapping says
bool menuChord(HeldKeys held);
