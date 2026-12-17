// t-NES: T-Deck trackball for the menus: pulses -> steps, click (GPL-3.0)
#pragma once
#include "NavInput.h"
#include <cstdint>

class Trackball {
public:
  void begin();
  Nav take();                       // next step or click (on release, debounced); call often
  bool buttonDown() const;
  void ignoreHeldClick();           // a click still held now does not count when released
  uint32_t lastActivityMs() const;
  void remote(Nav n);               // remote control over USB: one step or a click
};

extern Trackball trackball;
