// t-NES: ST7789 320x240 on the SPI bus shared with the SD card (GPL-3.0)
#pragma once
#include <SPI.h>
#include <cstdint>

extern SPIClass LCDspi; // FSPI: SCK 40, MISO 38, MOSI 41 (also used by the SD card)

namespace Display {
constexpr uint16_t WIDTH = 320, HEIGHT = 240;
void begin();
void fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t rgb565);
// px: w*h pixels in panel order (panelColor()); one SPI transaction per call
void push(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *px);
void sleep(bool asleep); // backlight and display sleep
} // namespace Display

static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}
// pixel value as the panel needs it in a buffer for push(). Checked on the
// T-Deck: the plain RGB565 value is right (a byte swap gives wrong colours)
static inline uint16_t panelColor(uint16_t c) { return c; }
