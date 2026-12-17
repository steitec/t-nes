// t-NES: T-Deck trackball (GPL-3.0)
#include "Trackball.h"
#include "ClickDetector.h"
#include <Arduino.h>
#include <atomic>

Trackball trackball;

static constexpr int TB_UP = 3, TB_DOWN = 15, TB_LEFT = 1, TB_RIGHT = 2, TB_CLICK = 0;
static constexpr uint32_t DEBOUNCE_MS = 30;

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static NavInput nav;
static ClickDetector clicks;
static std::atomic<uint32_t> lastActivity{0};
static bool stable = false;      // debounced button state
static bool raw = false;
static uint32_t rawSince = 0;

static void IRAM_ATTR pulse(Nav d) {
  portENTER_CRITICAL_ISR(&mux);
  nav.pulse(d);
  portEXIT_CRITICAL_ISR(&mux);
  lastActivity.store(millis());
}
static void IRAM_ATTR isrUp() { pulse(Nav::Up); }
static void IRAM_ATTR isrDown() { pulse(Nav::Down); }
static void IRAM_ATTR isrLeft() { pulse(Nav::Left); }
static void IRAM_ATTR isrRight() { pulse(Nav::Right); }

void Trackball::begin() {
  for (int p : {TB_UP, TB_DOWN, TB_LEFT, TB_RIGHT, TB_CLICK}) {
    pinMode(p, INPUT_PULLUP);
  }
  attachInterrupt(TB_UP, isrUp, FALLING);
  attachInterrupt(TB_DOWN, isrDown, FALLING);
  attachInterrupt(TB_LEFT, isrLeft, FALLING);
  attachInterrupt(TB_RIGHT, isrRight, FALLING);
  raw = stable = buttonDown();
  clicks.reset(stable);
  lastActivity.store(millis());
}

bool Trackball::buttonDown() const { return digitalRead(TB_CLICK) == LOW; }

void Trackball::remote(Nav n) {
  portENTER_CRITICAL(&mux);
  if (n == Nav::Click) {
    nav.click();
  } else {
    for (int i = 0; i < NavInput::PULSES_PER_STEP; i++) {
      nav.pulse(n);
    }
  }
  portEXIT_CRITICAL(&mux);
  lastActivity.store(millis());
}

void Trackball::ignoreHeldClick() { clicks.reset(stable); }

Nav Trackball::take() {
  uint32_t now = millis();
  bool r = buttonDown();
  if (r != raw) {
    raw = r;
    rawSince = now;
  } else if (r != stable && now - rawSince >= DEBOUNCE_MS) {
    stable = r;
    lastActivity.store(now);
  }
  if (clicks.update(stable)) {
    portENTER_CRITICAL(&mux);
    nav.click();
    portEXIT_CRITICAL(&mux);
  }
  portENTER_CRITICAL(&mux);
  Nav v = nav.take();
  portEXIT_CRITICAL(&mux);
  return v;
}

uint32_t Trackball::lastActivityMs() const { return lastActivity.load(); }
