// t-NES: trackball pulses -> menu steps (GPL-3.0)
// The trackball sends a pulse per small movement; PULSES_PER_STEP pulses in the
// same direction make one menu step. Not thread-safe: the caller locks.
#pragma once
#include <cstdint>

enum class Nav : uint8_t { None, Up, Down, Left, Right, Click };

struct NavInput {
  static constexpr uint8_t PULSES_PER_STEP = 2;
  static constexpr uint8_t QUEUE = 8;
  void pulse(Nav dir); // another direction resets the count
  void click();
  Nav take();          // next step or click, None if nothing

private:
  void push(Nav v);
  Nav queue[QUEUE] = {};
  uint8_t head = 0, count = 0;
  Nav lastDir = Nav::None;
  uint8_t pulses = 0;
};
