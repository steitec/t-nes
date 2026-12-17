// t-NES: LilyGO T-Deck board (GPL-3.0); power off and T-Boot detection as in t-64
#include "TDeckBoard.h"
#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_ota_ops.h>
#include <esp_sleep.h>

namespace TDeckBoard {

void powerOn() {
  // after a wake from deep sleep the click pin is still an RTC pin
  rtc_gpio_deinit((gpio_num_t)WAKE_PIN);
  setCpuFrequencyMhz(240);
  pinMode(PWR_ON, OUTPUT);
  digitalWrite(PWR_ON, HIGH);
  for (int pin : {LORA_CS, SD_CS, LCD_CS}) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH);
  }
  pinMode(BACKLIGHT, OUTPUT);
  digitalWrite(BACKLIGHT, LOW);
  analogSetPinAttenuation(BAT_ADC, ADC_11db);
}

void backlight(bool on) { digitalWrite(BACKLIGHT, on ? HIGH : LOW); }

uint16_t batteryMv() {
  uint32_t mv = analogReadMilliVolts(BAT_ADC);
  return mv ? (uint16_t)(mv * 2) : 0;
}

void powerOff() {
  backlight(false);
  pinMode(WAKE_PIN, INPUT_PULLUP);
  while (digitalRead(WAKE_PIN) == LOW) {
    delay(10); // wait until the click is released
  }
  delay(100);
  // in deep sleep only the RTC pull-up holds the pin high
  rtc_gpio_pullup_en((gpio_num_t)WAKE_PIN);
  rtc_gpio_pulldown_dis((gpio_num_t)WAKE_PIN);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)WAKE_PIN, 0);
  esp_deep_sleep_start();
}

bool underTBoot() {
  const esp_partition_t *run = esp_ota_get_running_partition();
  return run && (run->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_0 ||
                 run->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1);
}

} // namespace TDeckBoard
