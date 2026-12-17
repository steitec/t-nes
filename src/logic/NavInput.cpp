// t-NES: trackball pulses -> menu steps (GPL-3.0)
#include "NavInput.h"

void NavInput::push(Nav v) {
  if (count == QUEUE) { // drop the oldest
    head = (head + 1) % QUEUE;
    count--;
  }
  queue[(head + count) % QUEUE] = v;
  count++;
}

void NavInput::pulse(Nav dir) {
  if (dir != lastDir) {
    lastDir = dir;
    pulses = 0;
  }
  if (++pulses >= PULSES_PER_STEP) {
    pulses = 0;
    push(dir);
  }
}

void NavInput::click() { push(Nav::Click); }

Nav NavInput::take() {
  if (count == 0) {
    return Nav::None;
  }
  Nav v = queue[head];
  head = (head + 1) % QUEUE;
  count--;
  return v;
}
