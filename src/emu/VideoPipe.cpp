// t-NES: NES frames to the display (GPL-3.0)
#include "VideoPipe.h"
#include "../hw/Display.h"
#include "Perf.h"
#include <Arduino.h>
#include <atomic>
#include <esp_heap_caps.h>

static bitmap_t *bufs[2] = {nullptr, nullptr};
static int back = 0;
static uint16_t palette[256];
static uint16_t *lines[2] = {nullptr, nullptr}; // 16 converted lines each: one is sent, one is filled
static TaskHandle_t task = nullptr;
static std::atomic<bool> busyFlag{false};
static std::atomic<bool> paused{true};
static std::atomic<bool> borders{true};
static std::atomic<uint32_t> pushed{0};
static std::atomic<uint32_t> presented{0}; // buffer swaps

static uint8_t *allocFrame() {
  uint8_t *p = (uint8_t *)heap_caps_malloc(VideoPipe::W * VideoPipe::H,
                                           MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!p) {
    p = (uint8_t *)heap_caps_malloc(VideoPipe::W * VideoPipe::H, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  }
  return p;
}

static void displayTask(void *) {
  using namespace VideoPipe;
  while (true) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    if (paused.load()) {
      busyFlag.store(false);
      continue;
    }
    if (borders.exchange(false)) {
      Display::fill(0, 0, X_OFFSET, H, 0);
      Display::fill(X_OFFSET + W, 0, Display::WIDTH - X_OFFSET - W, H, 0);
    }
    bitmap_t *front = bufs[back ^ 1];
    for (int y0 = 0; y0 < H; y0 += 16) {
#ifdef TNES_PERF
      uint32_t t0 = Perf::now();
#endif
      uint16_t *block = lines[(y0 / 16) & 1];
      for (int y = 0; y < 16; y++) {
        const uint8_t *src = front->line[y0 + y];
        uint16_t *dst = block + y * W;
        for (int x = 0; x < W; x++) {
          dst[x] = palette[src[x]];
        }
      }
#ifdef TNES_PERF
      uint32_t t1 = Perf::now();
#endif
      Display::pushAsync(X_OFFSET, y0, W, 16, block); // waits for the block before
#ifdef TNES_PERF
      Perf::convertUs += t1 - t0;
      Perf::pushUs += Perf::now() - t1;
#endif
    }
#ifdef TNES_PERF
    uint32_t t2 = Perf::now();
#endif
    Display::pushWait();
#ifdef TNES_PERF
    Perf::pushUs += Perf::now() - t2;
#endif
    pushed++;
    busyFlag.store(false);
  }
}

namespace VideoPipe {

bool begin() {
  for (int i = 0; i < 2; i++) {
    uint8_t *mem = allocFrame();
    if (!mem) {
      return false;
    }
    memset(mem, 0, W * H);
    bufs[i] = bmp_createhw(mem, W, H, W);
  }
  for (auto &l : lines) {
    l = (uint16_t *)heap_caps_malloc(W * 16 * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA);
    if (!l) {
      return false;
    }
  }
  xTaskCreatePinnedToCore(displayTask, "video", 4096, nullptr, 3, &task, 0);
  return true;
}

bitmap_t *backBuffer() { return bufs[back]; }

bool present() {
  if (busyFlag.load() || paused.load()) {
    return false;
  }
  presented++;
  back ^= 1;
  busyFlag.store(true);
  xTaskNotifyGive(task);
  return true;
}

void setPalette(const rgb_t *pal) {
  for (int i = 0; i < 256; i++) {
    palette[i] = panelColor(rgb565(pal[i].r, pal[i].g, pal[i].b));
  }
}

void pause(bool p) {
  if (p) {
    paused.store(true);
    while (busyFlag.load()) { // let a running push finish
      vTaskDelay(1);
    }
  } else {
    borders.store(true);
    paused.store(false);
  }
}

bool busy() { return busyFlag.load(); }
bool showing() { return !paused.load(); }

uint16_t *snapshot() {
  uint8_t *idx = (uint8_t *)heap_caps_malloc(W * H, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  uint16_t *out = (uint16_t *)heap_caps_malloc(W * H * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!bufs[0] || !idx || !out) {
    free(idx);
    free(out);
    return nullptr;
  }
  // the game goes on: if the buffers were swapped while copying, the core was already
  // drawing into this one, so copy again (copying is much faster than a frame)
  for (int attempt = 0; attempt < 5; attempt++) {
    uint32_t before = presented.load();
    memcpy(idx, bufs[back ^ 1]->line[0], W * H);
    if (presented.load() == before) {
      break;
    }
  }
  for (int i = 0; i < W * H; i++) {
    out[i] = palette[idx[i]];
  }
  free(idx);
  return out;
}
uint32_t pushedFrames() { return pushed.load(); }

} // namespace VideoPipe
