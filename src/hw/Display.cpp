// t-NES: ST7789 320x240 (GPL-3.0); init sequence from t-64 (Waveshare demo, adjusted for the T-Deck)
#include "Display.h"
#include "../board/TDeckBoard.h"
#include <Arduino.h>

SPIClass LCDspi(FSPI);

static constexpr int PIN_SCK = 40, PIN_MISO = 38, PIN_MOSI = 41, CS = 12, DC = 11;
static constexpr uint32_t FREQ = 40000000;
static const SPISettings SETTINGS(FREQ, MSBFIRST, SPI_MODE0);

static void cmd(uint8_t c) {
  digitalWrite(DC, LOW);
  LCDspi.write(c);
  digitalWrite(DC, HIGH);
}

static void command(uint8_t c, const uint8_t *data = nullptr, size_t n = 0) {
  LCDspi.beginTransaction(SETTINGS);
  digitalWrite(CS, LOW);
  cmd(c);
  if (n) {
    LCDspi.writeBytes(data, n);
  }
  digitalWrite(CS, HIGH);
  LCDspi.endTransaction();
}

// inside a transaction with CS low
static void window(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
  uint16_t x1 = x + w - 1, y1 = y + h - 1;
  uint8_t cx[4] = {(uint8_t)(x >> 8), (uint8_t)x, (uint8_t)(x1 >> 8), (uint8_t)x1};
  uint8_t cy[4] = {(uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(y1 >> 8), (uint8_t)y1};
  cmd(0x2A);
  LCDspi.writeBytes(cx, 4);
  cmd(0x2B);
  LCDspi.writeBytes(cy, 4);
  cmd(0x2C);
}

namespace Display {

void begin() {
  pinMode(CS, OUTPUT);
  digitalWrite(CS, HIGH);
  pinMode(DC, OUTPUT);
  LCDspi.begin(PIN_SCK, PIN_MISO, PIN_MOSI);
  command(0x01); // software reset (no reset line on the T-Deck)
  delay(150);
  command(0x11); // sleep out
  delay(120);
  static const uint8_t madctl = 0x68; // MX | MV: landscape as in T-Boot; BGR: the panel has blue and red swapped
  command(0x36, &madctl, 1);
  static const uint8_t colmod = 0x05; // 16 bit
  command(0x3A, &colmod, 1);
  static const uint8_t b0[] = {0x00, 0xE8};
  command(0xB0, b0, sizeof(b0));
  static const uint8_t b2[] = {0x0C, 0x0C, 0x00, 0x33, 0x33};
  command(0xB2, b2, sizeof(b2));
  static const uint8_t b7 = 0x75, bb = 0x1A, c0 = 0x2C, c3 = 0x13, c4 = 0x20, c6 = 0x0F;
  command(0xB7, &b7, 1);
  command(0xBB, &bb, 1);
  command(0xC0, &c0, 1);
  static const uint8_t c2[] = {0x01, 0xFF};
  command(0xC2, c2, sizeof(c2));
  command(0xC3, &c3, 1);
  command(0xC4, &c4, 1);
  command(0xC6, &c6, 1);
  static const uint8_t d0[] = {0xA4, 0xA1};
  command(0xD0, d0, sizeof(d0));
  static const uint8_t d6 = 0xA1;
  command(0xD6, &d6, 1);
  static const uint8_t e0[] = {0xD0, 0x0D, 0x14, 0x0D, 0x0D, 0x09, 0x38,
                               0x44, 0x4E, 0x3A, 0x17, 0x18, 0x2F, 0x30};
  command(0xE0, e0, sizeof(e0));
  static const uint8_t e1[] = {0xD0, 0x09, 0x0F, 0x08, 0x07, 0x14, 0x37,
                               0x44, 0x4D, 0x38, 0x15, 0x16, 0x2C, 0x2E};
  command(0xE1, e1, sizeof(e1));
  command(0x21); // inversion on
  fill(0, 0, WIDTH, HEIGHT, 0);
  command(0x29); // display on
  TDeckBoard::backlight(true);
}

void fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
  static uint16_t line[WIDTH];
  uint16_t c = swap16(color);
  for (int i = 0; i < w; i++) {
    line[i] = c;
  }
  LCDspi.beginTransaction(SETTINGS);
  digitalWrite(CS, LOW);
  window(x, y, w, h);
  for (int r = 0; r < h; r++) {
    LCDspi.writeBytes((const uint8_t *)line, w * 2);
  }
  digitalWrite(CS, HIGH);
  LCDspi.endTransaction();
}

void push(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *px) {
  LCDspi.beginTransaction(SETTINGS);
  digitalWrite(CS, LOW);
  window(x, y, w, h);
  LCDspi.writeBytes((const uint8_t *)px, (size_t)w * h * 2);
  digitalWrite(CS, HIGH);
  LCDspi.endTransaction();
}

void sleep(bool asleep) {
  if (asleep) {
    TDeckBoard::backlight(false);
    command(0x10);
  } else {
    command(0x11);
    delay(120);
    TDeckBoard::backlight(true);
  }
}

} // namespace Display
