// t-NES – NES emulator for the LilyGO T-Deck (GPL-3.0)
#include <Arduino.h>
#include <esp_app_desc.h>
#include "board/TDeckBoard.h"

void setup() {
  Serial.begin(115200);
  TDeckBoard::powerOn();
  delay(500);
  Serial.printf("t-NES %s underTBoot=%d\n", esp_app_get_description()->version,
                TDeckBoard::underTBoot() ? 1 : 0);
}

void loop() { delay(1000); }
