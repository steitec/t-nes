// t-NES – NES emulator for the LilyGO T-Deck (GPL-3.0)
#include <Arduino.h>
#include <esp_app_desc.h>
#include "board/TDeckBoard.h"
#include "hw/Keyboard.h"
#include "hw/Trackball.h"
#include "hw/Display.h"
#include "ui/TextScreen.h"
extern "C" {
#include "nes.h"
#include "nesstate.h"
}

void setup() {
  Serial.begin(115200);
  TDeckBoard::powerOn();
  delay(500);
  Serial.printf("t-NES %s underTBoot=%d\n", esp_app_get_description()->version,
                TDeckBoard::underTBoot() ? 1 : 0);
  KbFirmware fw = keyboard.begin();
  Serial.printf("keyboard firmware=%d (0 TKeyboard, 1 raw, 2 chars, 3 none)\n", (int)fw);
  trackball.begin();
  Display::begin();
  screen.clear(COL_BG);
  screen.text(0, 0, "t-NES", COL_TITLE, COL_BG);
  screen.text(0, 2, "Umlaute: äöü ÄÖÜ ß – gut lesbar?", COL_FG, COL_BG);
  screen.bar(4, COL_BAR);
  screen.text(1, 4, "Auswahlbalken (invertiert)", COL_FG, COL_BAR);
  screen.text(0, 6, "Ein sehr langer Name, der am Rand abgeschnitten wird", COL_DIM, COL_BG);
  screen.text(0, 29, "unten links", COL_WARN, COL_BG);
  screen.flush();
  // link check of the core (Task 7); replaced by NesRunner in Task 8
  volatile void *probe[] = {(void *)nes_create, (void *)nes_insertcart, (void *)nes_frame,
                            (void *)state_save_to, (void *)state_load_from};
  Serial.printf("core %p %p %p %p %p\n", probe[0], probe[1], probe[2], probe[3], probe[4]);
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
