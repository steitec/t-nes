// t-NES – NES emulator for the LilyGO T-Deck (GPL-3.0)
#include "App.h"
#include <Arduino.h>

void setup() {
  Serial.setRxBufferSize(8192); // USB upload of games
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0); // never wait for a USB host: logging must not slow the game down
  App::run(); // never returns; runs in the Arduino loop task on core 1
}

void loop() {}
