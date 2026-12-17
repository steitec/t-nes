// t-NES: T-Deck keyboard on I2C 0x55 (GPL-3.0)
#include "Keyboard.h"
#include <Arduino.h>
#include <Wire.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "TBootKbLight.h"

Keyboard keyboard;

static constexpr uint8_t KB_ADDR = 0x55;
static constexpr int I2C_SDA = 18, I2C_SCL = 8;
static const char *TAG = "kb";

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static EventDecoder events;          // event mode
static HeldKeys rawPrev = 0;         // raw mode: last state
static HeldKeys rawIgnored = 0;      // raw mode: held across releaseAll()
static CharTaps taps;                // character mode
static uint8_t presses[8];
static uint8_t pressHead = 0, pressCount = 0;
static std::atomic<uint32_t> lastActivity{0};
static HeldKeys remoteHeld = 0, remoteIgnored = 0; // remote control (USB)
static std::atomic<int> lightRequest{-1};  // duty to write, -1 none
static std::atomic<int> sleepRequest{-1};  // 1 sleep, 0 wake, -1 none
static std::atomic<bool> charModeRequest{false};
static std::atomic<bool> charModeDone{false};

static void writeCmd(uint8_t cmd) {
  Wire.beginTransmission(KB_ADDR);
  Wire.write(cmd);
  Wire.endTransmission(true); // STOP: T-Keyboard needs it before a read
}

static int readBytes(uint8_t *b, int n) {
  int got = Wire.requestFrom(KB_ADDR, (uint8_t)n);
  for (int i = 0; i < got; i++) {
    b[i] = Wire.read();
  }
  return got;
}

KbFirmware Keyboard::begin() {
  lastActivity.store(millis());
  Wire.begin(I2C_SDA, I2C_SCL);
  bool present = false;
  // the keyboard controller needs a moment after power-on
  for (int i = 0; i < 10 && !present; i++) {
    Wire.beginTransmission(KB_ADDR);
    present = (Wire.endTransmission() == 0);
    if (!present) {
      delay(100);
    }
  }
  if (!present) {
    fw = KbFirmware::None;
    ESP_LOGW(TAG, "keyboard not found");
    return fw;
  }
  uint8_t b[5] = {};
  writeCmd(0x08);
  int n = readBytes(b, 2);
#ifdef TNES_FORCE_OLD_KB
  n = 0;
#endif
  if (isTKeyboard(n, b[0], b[1])) {
    writeCmd(0x07); // event mode
    fw = KbFirmware::TKeyboard;
  } else {
    writeCmd(0x03); // raw mode, LilyGO firmware from 2025-06
    delay(20);
    n = readBytes(b, 5);
    if (rawProbeOk(n, b)) {
      fw = KbFirmware::OriginalRaw;
      rawPrev = rawToHeld(b);
      rawIgnored = rawPrev;
    } else {
      writeCmd(0x04);
      fw = KbFirmware::OriginalChars;
    }
  }
  ESP_LOGI(TAG, "firmware %d", (int)fw);
  xTaskCreatePinnedToCore(pollTask, "kb", 3072, this, 2, nullptr, 0);
  return fw;
}

void Keyboard::pushPress(uint8_t key) {
  if (key >= KEY_COUNT) {
    return;
  }
  if (pressCount == sizeof(presses)) {
    pressHead = (pressHead + 1) % sizeof(presses);
    pressCount--;
  }
  presses[(pressHead + pressCount) % sizeof(presses)] = key;
  pressCount++;
}

void Keyboard::poll() {
  uint32_t now = millis();
  if (fw == KbFirmware::TKeyboard) {
    int light = lightRequest.exchange(-1);
    if (light >= 0) {
      tbootKbLightWrite(Wire, (uint8_t)light);
    }
    int sl = sleepRequest.exchange(-1);
    if (sl == 1) {
      tbootKbSleep(Wire);
    } else if (sl == 0) {
      tbootKbWake(Wire);
    }
  }
  if (charModeRequest.load()) {
    writeCmd(0x04);
    charModeDone.store(true);
    vTaskDelete(nullptr);
  }

  switch (fw) {
  case KbFirmware::TKeyboard: {
    // drain up to 8 events per poll
    for (int i = 0; i < 8; i++) {
      uint8_t ev = 0;
      if (readBytes(&ev, 1) != 1 || ev == 0) {
        break;
      }
      lastActivity.store(now);
      portENTER_CRITICAL(&mux);
      events.onEvent(ev);
      if (!(ev & 0x80) && ev != 0x7F) {
        pushPress((ev & 0x7F) - 1);
      }
      bool resync = events.resyncRequest;
      events.resyncRequest = false;
      portEXIT_CRITICAL(&mux);
      if (resync) {
        writeCmd(0x07);
      }
    }
    break;
  }
  case KbFirmware::OriginalRaw: {
    uint8_t b[5];
    if (readBytes(b, 5) != 5) {
      break;
    }
    if (rawLooksLikeChar(b)) { // really old firmware after all
      fw = KbFirmware::OriginalChars;
      break;
    }
    HeldKeys h = rawToHeld(b);
    bool changed = (h != rawPrev);
    portENTER_CRITICAL(&mux);
    HeldKeys pressed = h & ~rawPrev;
    for (uint8_t k = 0; k < KEY_COUNT; k++) {
      if (pressed >> k & 1) {
        pushPress(k);
      }
    }
    rawIgnored &= h; // released keys are no longer ignored
    rawPrev = h;
    portEXIT_CRITICAL(&mux);
    if (changed) {
      lastActivity.store(now);
    }
    break;
  }
  case KbFirmware::OriginalChars: {
    uint8_t ch = 0;
    if (readBytes(&ch, 1) == 1 && ch) {
      lastActivity.store(now);
      portENTER_CRITICAL(&mux);
      taps.onChar(ch, now);
      pushPress(charToKey(ch));
      portEXIT_CRITICAL(&mux);
    }
    break;
  }
  default:
    break;
  }
}

void Keyboard::pollTask(void *self) {
  Keyboard *kb = static_cast<Keyboard *>(self);
  while (true) {
    kb->poll();
    vTaskDelay(pdMS_TO_TICKS(kb->fw == KbFirmware::OriginalChars ? 10 : 5));
  }
}

HeldKeys Keyboard::held() const {
  HeldKeys h = 0;
  uint32_t now = millis();
  portENTER_CRITICAL(&mux);
  switch (fw) {
  case KbFirmware::TKeyboard: h = events.effective(); break;
  case KbFirmware::OriginalRaw: h = rawPrev & ~rawIgnored; break;
  case KbFirmware::OriginalChars: h = taps.held(now); break;
  default: break;
  }
  h |= remoteHeld & ~remoteIgnored;
  portEXIT_CRITICAL(&mux);
  return h;
}

uint8_t Keyboard::takeNewPress() {
  uint8_t k = KEY_NONE;
  portENTER_CRITICAL(&mux);
  if (pressCount) {
    k = presses[pressHead];
    pressHead = (pressHead + 1) % sizeof(presses);
    pressCount--;
  }
  portEXIT_CRITICAL(&mux);
  return k;
}

// synchronous: the next held() in the caller already sees the keys as released
// (the decoder state is only touched under mux, so no need to wait for the task)
void Keyboard::releaseAll() {
  portENTER_CRITICAL(&mux);
  events.releaseAll();
  rawIgnored = rawPrev;
  taps.clear();
  pressCount = 0;
  remoteIgnored = remoteHeld;
  portEXIT_CRITICAL(&mux);
}

void Keyboard::remoteKey(uint8_t key, bool down) {
  if (key >= KEY_COUNT) {
    return;
  }
  HeldKeys bit = (HeldKeys)1 << key;
  portENTER_CRITICAL(&mux);
  if (down) {
    remoteHeld |= bit;
    remoteIgnored &= ~bit;
    pushPress(key);
  } else {
    remoteHeld &= ~bit;
    remoteIgnored &= ~bit;
  }
  portEXIT_CRITICAL(&mux);
  lastActivity.store(millis());
}
uint32_t Keyboard::lastActivityMs() const { return lastActivity.load(); }
void Keyboard::setLight(uint8_t duty) { lightRequest.store(duty); }
void Keyboard::sleep(bool asleep) { sleepRequest.store(asleep ? 1 : 0); }

void Keyboard::characterMode() {
  if (fw == KbFirmware::None) {
    return;
  }
  charModeRequest.store(true);
  for (int i = 0; i < 50 && !charModeDone.load(); i++) {
    delay(5);
  }
}
