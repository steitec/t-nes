// t-NES: NES frames (256x240, 8-bit palette indices) to the display (GPL-3.0)
// Two buffers: the core draws into the back buffer (core 1); a display task on
// core 0 converts the front buffer with the palette and pushes it in blocks of
// 16 lines, x offset 32. A frame is skipped if the display task is still busy.
#pragma once
#include <cstdint>

extern "C" {
#include "bitmap.h"
#include "noftypes.h"
}

namespace VideoPipe {
constexpr int W = 256, H = 240, X_OFFSET = 32;
bool begin();
bitmap_t *backBuffer();
bool present();                 // false: skipped (display still busy)
void setPalette(const rgb_t *pal); // 256 entries
void pause(bool p);             // paused: the display task pushes nothing; on resume borders and frame are redrawn
bool busy();
bool showing();                 // the game picture is on the display (not paused)
uint16_t *snapshot();           // copy of the last frame shown (W*H RGB565, in PSRAM; caller frees), nullptr: no memory
uint32_t pushedFrames();        // frames shown since start (for the FPS log)
} // namespace VideoPipe
