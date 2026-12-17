// t-NES: T-Deck keyboard on I2C 0x55 (GPL-3.0)
// T-Keyboard firmware: event mode (press and release of every key).
// Original firmware: raw mode (polled columns) if available, else characters
// (each character holds its key for 50 ms). All I2C runs in one poll task.
#pragma once
#include "KbDecode.h"
#include <cstdint>

class Keyboard {
public:
  KbFirmware begin();               // finds the keyboard, detects the firmware, starts the poll task
  KbFirmware firmware() const { return fw; }
  HeldKeys held() const;            // keys held right now
  uint8_t takeNewPress();           // next newly pressed key number, KEY_NONE if none
  void releaseAll();                // held keys stay silent until pressed again; drops pending presses
  void remoteKey(uint8_t key, bool down); // remote control over USB: works like the real key
  uint32_t lastActivityMs() const;  // millis() of the last press or release
  void setLight(uint8_t duty);      // T-Keyboard only
  void sleep(bool asleep);          // 0x05 / 0x06, T-Keyboard only
  void characterMode();             // back to 0x04 (before returning to T-Boot); blocks until sent

private:
  static void pollTask(void *self);
  void poll();
  void pushPress(uint8_t key);
  KbFirmware fw = KbFirmware::None;
};

extern Keyboard keyboard;
