// t-NES: one NES game, driven frame by frame (GPL-3.0)
#include "NesRunner.h"
#include "../hw/Audio.h"
#include "Perf.h"
#include "VideoPipe.h"
#ifdef TNES_PERF
#include <Arduino.h>
#endif

extern "C" {
#include "nes.h"
#include "nes_apu.h"
#include "nes_rom.h"
#include "nesinput.h"
#include "nesstate.h"
}

NesRunner runner;

static nesinput_t joypad = {INP_JOYPAD0, 0};
static bool joypadRegistered = false;
static constexpr uint32_t REFRESH = 60; // nofrendo's NES_REFRESH_RATE (the APU is set up for it)

bool NesRunner::load(const std::string &romPath) {
  unload();
  if (!joypadRegistered) {
    input_register(&joypad);
    joypadRegistered = true;
  }
  nes_t *m = nes_create();
  if (!m) {
    error = "Not enough memory";
    return false;
  }
  if (nes_insertcart(romPath.c_str(), m)) {
    // nes_insertcart has freed the machine
    error = "Cannot load the game (file or mapper)";
    return false;
  }
  machine = m;
  rom = romPath;
  error = "";
  sampleAcc = 0;
  return true;
}

#ifdef TNES_PERF
// every 5 s: emulated and shown frames per second, average times per frame
static void perfLog(uint32_t emuUs, uint32_t apuUs, uint32_t waitUs) {
  static uint32_t start = 0, last = 0, frames = 0, emu = 0, emuMax = 0, apu = 0, wait = 0, shown = 0;
  uint32_t now = Perf::now();
  if (frames == 0 || now - last > 200000) { // first frame, or back from a menu: start again
    start = now;
    frames = emu = emuMax = apu = wait = 0;
    shown = VideoPipe::pushedFrames();
    Perf::convertUs = 0;
    Perf::pushUs = 0;
    frames = 1; // only marks "running"; not counted below
    last = now;
    return;
  }
  last = now;
  frames++;
  emu += emuUs;
  emuMax = emuUs > emuMax ? emuUs : emuMax;
  apu += apuUs;
  wait += waitUs;
  uint32_t span = now - start;
  if (span < 5000000) {
    return;
  }
  uint32_t n = frames - 1, pushed = VideoPipe::pushedFrames() - shown;
  uint32_t conv = Perf::convertUs.exchange(0), push = Perf::pushUs.exchange(0);
  uint32_t d = pushed ? pushed : 1;
  Serial.printf("PERF emu %.1f fps, shown %.1f fps | us/frame: emu %u (max %u) apu %u audio-wait %u | "
                "us/shown: convert %u push %u\n",
                n * 1e6f / span, pushed * 1e6f / span, (unsigned)(emu / n), (unsigned)emuMax,
                (unsigned)(apu / n), (unsigned)(wait / n), (unsigned)(conv / d), (unsigned)(push / d));
  start = now;
  frames = 1;
  emu = emuMax = apu = wait = 0;
  shown += pushed;
}
#endif

void NesRunner::step(uint8_t nesBits) {
  if (!machine) {
    return;
  }
  joypad.data = nesBits;
#ifdef TNES_PERF
  uint32_t t0 = Perf::now();
#endif
  nes_frame(true);
#ifdef TNES_PERF
  uint32_t t1 = Perf::now();
#endif
  VideoPipe::present();
  static int16_t samples[Audio::SAMPLE_RATE / REFRESH + 2];
  sampleAcc += Audio::SAMPLE_RATE;
  int n = sampleAcc / REFRESH;
  sampleAcc -= n * REFRESH;
  apu_process(samples, n);
#ifdef TNES_PERF
  uint32_t t2 = Perf::now();
#endif
  Audio::writeFrame(samples, n);
#ifdef TNES_PERF
  perfLog(t1 - t0, t2 - t1, Perf::now() - t2);
#endif
}

void NesRunner::reset() {
  if (machine) {
    nes_reset(SOFT_RESET);
  }
}

void NesRunner::unload() {
  if (machine) {
    nes_t *m = (nes_t *)machine;
    nes_destroy(&m);
    machine = nullptr;
  }
  rom.clear();
}

uint8_t *NesRunner::sram() {
  if (!machine) {
    return nullptr;
  }
  rominfo_t *ri = ((nes_t *)machine)->rominfo;
  return (ri && (ri->flags & ROM_FLAG_BATTERY)) ? ri->sram : nullptr;
}

size_t NesRunner::sramSize() {
  if (!sram()) {
    return 0;
  }
  return (size_t)((nes_t *)machine)->rominfo->sram_banks * 0x400;
}

bool NesRunner::saveState(const std::string &path) {
  return machine && state_save_to(path.c_str()) == 0;
}

bool NesRunner::loadState(const std::string &path) {
  return machine && state_load_from(path.c_str()) == 0;
}
