// t-NES: T-Deck keys -> NES pad (GPL-3.0)
#include "KeyMap.h"

static const uint8_t BUTTON_BITS[(int)NesButton::Count] = {
    NES_UP, NES_DOWN, NES_LEFT, NES_RIGHT, NES_B, NES_A, NES_START, NES_SELECT};

KeyMap KeyMap::defaults() {
  KeyMap m;
  m.key[(int)NesButton::Up] = 1;      // W
  m.key[(int)NesButton::Down] = 8;    // S
  m.key[(int)NesButton::Left] = 3;    // A
  m.key[(int)NesButton::Right] = 9;   // D
  m.key[(int)NesButton::B] = 34;      // K
  m.key[(int)NesButton::A] = 29;      // L
  m.key[(int)NesButton::Start] = 24;  // Enter
  m.key[(int)NesButton::Select] = 17; // right Shift
  return m;
}

void KeyMap::assign(NesButton b, uint8_t keyNo) {
  if (keyNo >= KEY_COUNT || b >= NesButton::Count) {
    return;
  }
  for (uint8_t &k : key) {
    if (k == keyNo) {
      k = KEY_NONE;
    }
  }
  key[(int)b] = keyNo;
}

uint8_t KeyMap::nesBits(HeldKeys held) const {
  uint8_t bits = 0;
  for (int i = 0; i < (int)NesButton::Count; i++) {
    if (key[i] < KEY_COUNT && (held >> key[i]) & 1) {
      bits |= BUTTON_BITS[i];
    }
  }
  return bits;
}

bool KeyMap::fromBlob(const uint8_t *p, size_t n) {
  if (n != (size_t)NesButton::Count) {
    return false;
  }
  HeldKeys seen = 0;
  for (size_t i = 0; i < n; i++) {
    if (p[i] == KEY_NONE) {
      continue;
    }
    if (p[i] >= KEY_COUNT || (seen >> p[i]) & 1) {
      return false;
    }
    seen |= 1ull << p[i];
  }
  for (size_t i = 0; i < n; i++) {
    key[i] = p[i];
  }
  return true;
}

void KeyMap::toBlob(uint8_t out[8]) const {
  for (int i = 0; i < (int)NesButton::Count; i++) {
    out[i] = key[i];
  }
}

bool menuChord(HeldKeys held) {
  return (held >> KEY_ALT & 1) && (held >> KEY_BACKSPACE & 1);
}
