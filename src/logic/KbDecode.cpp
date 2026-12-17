// t-NES: T-Deck keyboard firmware detection and decoding (GPL-3.0)
#include "KbDecode.h"

bool isTKeyboard(int n, uint8_t b0, uint8_t b1) { return n == 2 && b0 == 0xC3 && b1 >= 1; }

bool rawProbeOk(int n, const uint8_t b[5]) {
  if (n != 5) {
    return false;
  }
  for (int i = 0; i < 5; i++) {
    if (b[i] & 0x80) {
      return false;
    }
  }
  return true;
}

void EventDecoder::onEvent(uint8_t ev) {
  if (ev == 0) {
    return;
  }
  if (ev == 0x7F) {
    held = 0;
    ignored = 0;
    resyncRequest = true;
    return;
  }
  uint8_t num = (ev & 0x7F);
  if (num == 0 || num > KEY_COUNT) {
    return;
  }
  HeldKeys bit = 1ull << (num - 1);
  if (ev & 0x80) {
    held &= ~bit;
    ignored &= ~bit;
  } else {
    held |= bit;
  }
}

void EventDecoder::releaseAll() { ignored = held; }

HeldKeys rawToHeld(const uint8_t b[5]) {
  HeldKeys h = 0;
  for (int col = 0; col < 5; col++) {
    for (int row = 0; row < 7; row++) {
      if (b[col] & (1 << row)) {
        h |= 1ull << (col * 7 + row);
      }
    }
  }
  return h;
}

bool rawLooksLikeChar(const uint8_t b[5]) {
  return (b[0] & 0x60) == 0x60 && !(b[1] | b[2] | b[3] | b[4]);
}

// characters of the stock firmware: lower case layer and Sym layer, per key number
static const char PLAIN[KEY_COUNT] = {
    'q', 'w', 0, 'a', 0, ' ', 0,        // col 0
    'e', 's', 'd', 'p', 'x', 'z', 0,    // col 1
    'r', 'g', 't', 0, 'v', 'c', 'f',    // col 2
    'u', 'h', 'y', '\r', 'b', 'n', 'j', // col 3
    'o', 'l', 'i', 0x08, '$', 'm', 'k', // col 4
};
static const char SYM[KEY_COUNT] = {
    '#', '1', 0, '*', 0, 0, '0',        // col 0
    '2', '4', '5', '@', '8', '7', 0,    // col 1
    '3', '/', '(', 0, '?', '9', '6',    // col 2
    '_', ':', ')', 0, '!', ',', ';',    // col 3
    '+', '"', '-', 0, 0, '.', '\'',     // col 4
};

uint8_t charToKey(uint8_t ch) {
  if (ch >= 'A' && ch <= 'Z') {
    ch = ch - 'A' + 'a';
  }
  if (ch == 0) {
    return KEY_NONE;
  }
  for (uint8_t k = 0; k < KEY_COUNT; k++) {
    if ((uint8_t)PLAIN[k] == ch || (uint8_t)SYM[k] == ch) {
      return k;
    }
  }
  return KEY_NONE;
}

void CharTaps::onChar(uint8_t ch, uint32_t nowMs) {
  uint8_t k = charToKey(ch);
  if (k != KEY_NONE) {
    key = k;
    since = nowMs;
  }
}

HeldKeys CharTaps::held(uint32_t nowMs) const {
  if (key == KEY_NONE || nowMs - since >= TAP_MS) {
    return 0;
  }
  return 1ull << key;
}
