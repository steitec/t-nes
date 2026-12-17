// t-NES – NES emulator for the LilyGO T-Deck (GPL-3.0)
#include <Arduino.h>
#include <esp_app_desc.h>
#include "board/TDeckBoard.h"
#include "hw/Keyboard.h"
#include "hw/Trackball.h"

void setup() {
  Serial.begin(115200);
  TDeckBoard::powerOn();
  delay(500);
  Serial.printf("t-NES %s underTBoot=%d\n", esp_app_get_description()->version,
                TDeckBoard::underTBoot() ? 1 : 0);
  KbFirmware fw = keyboard.begin();
  Serial.printf("keyboard firmware=%d (0 TKeyboard, 1 raw, 2 chars, 3 none)\n", (int)fw);
  trackball.begin();
}

void loop() {
  static HeldKeys last = 0;
  HeldKeys h = keyboard.held();
  if (h != last) {
    Serial.printf("held=%010llx\n", (unsigned long long)h);
    last = h;
  }
  uint8_t k;
  while ((k = keyboard.takeNewPress()) != KEY_NONE) {
    Serial.printf("press %u\n", k);
  }
  Nav n = trackball.take();
  if (n != Nav::None) {
    Serial.printf("nav %d\n", (int)n);
  }
  delay(5);
}
