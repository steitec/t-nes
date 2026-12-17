// t-NES: LilyGO T-Deck board: power, bus chip selects, backlight, battery, power off (GPL-3.0)
#pragma once
#include <cstdint>

namespace TDeckBoard {
// pins (T-Deck / T-Deck Plus)
constexpr int PWR_ON = 10;     // HIGH: power for keyboard and peripherals
constexpr int LORA_CS = 9;     // keep HIGH (shared SPI bus)
constexpr int LCD_CS = 12;
constexpr int SD_CS = 39;
constexpr int BACKLIGHT = 42;
constexpr int BAT_ADC = 4;     // battery behind a 1:2 divider
constexpr int WAKE_PIN = 0;    // trackball click

void powerOn();
void backlight(bool on);
uint16_t batteryMv();          // 0 = unknown
[[noreturn]] void powerOff();  // display off, deep sleep; a trackball click wakes (restarts) the T-Deck
bool underTBoot();             // running from ota_0/ota_1, i.e. started by T-Boot
} // namespace TDeckBoard
