// t-NES: clock time from T-Boot or NTP (GPL-3.0)
#include "Clock.h"
#include "../board/TDeckBoard.h"
#include "TimeSource.h"
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <atomic>
#include <esp_wifi.h>
#include <time.h>

static const char *TAG = "clock";
static const char *TZ = "CET-1CEST,M3.5.0,M10.5.0/3"; // as T-Boot
static constexpr uint32_t NTP_TIMEOUT_MS = 10000;

static std::atomic<bool> running{false};
static std::atomic<bool> stopRequest{false};
static String ssid, pass;

static bool clockSet() {
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  return timeValid(t.tm_year + 1900);
}

static void wifiOff() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  esp_wifi_deinit();
}

static void ntpTask(void *) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  configTzTime(TZ, "pool.ntp.org");
  uint32_t t0 = millis();
  while (!stopRequest.load() && millis() - t0 < NTP_TIMEOUT_MS && !clockSet()) {
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  bool ok = clockSet();
  wifiOff();
  if (ok) {
    ESP_LOGI(TAG, "time via NTP (%u ms)", (unsigned)(millis() - t0));
  } else {
    ESP_LOGW(TAG, "%s", stopRequest.load() ? "wifi aborted" : "no time via NTP");
  }
  running.store(false);
  vTaskDelete(nullptr);
}

namespace Clock {

void begin() {
  setenv("TZ", TZ, 1);
  tzset();
  bool wifiOn = false;
  bool haveSsid = false;
  if (TDeckBoard::underTBoot()) {
    Preferences p;
    if (p.begin("tboot", true)) {
      wifiOn = p.getBool("wifi", false);
      p.end();
    }
    if (p.begin("tboot_wifi", true)) {
      ssid = p.getString("ssid", "");
      pass = p.getString("pass", "");
      p.end();
    }
    haveSsid = ssid.length() > 0;
  }
  switch (clockAction(clockSet(), TDeckBoard::underTBoot(), wifiOn, haveSsid)) {
  case ClockAction::UseSystemTime:
    ESP_LOGI(TAG, "time from T-Boot");
    break;
  case ClockAction::TryWifi:
    running.store(true);
    stopRequest.store(false);
    xTaskCreatePinnedToCore(ntpTask, "ntp", 4096, nullptr, 1, nullptr, 0);
    break;
  case ClockAction::NoTime:
    ESP_LOGI(TAG, "no time source");
    break;
  }
}

void abort() {
  if (!running.load()) {
    return;
  }
  stopRequest.store(true);
  while (running.load()) {
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

bool valid() { return clockSet(); }

} // namespace Clock
