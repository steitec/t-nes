// t-NES: one NES game, driven frame by frame (GPL-3.0)
#include "NesRunner.h"
#include "../hw/Audio.h"
#include "VideoPipe.h"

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
    error = "Nicht genug Speicher";
    return false;
  }
  if (nes_insertcart(romPath.c_str(), m)) {
    // nes_insertcart has freed the machine
    error = "Spiel konnte nicht geladen werden (Datei oder Mapper)";
    return false;
  }
  machine = m;
  rom = romPath;
  error = "";
  sampleAcc = 0;
  return true;
}

void NesRunner::step(uint8_t nesBits) {
  if (!machine) {
    return;
  }
  joypad.data = nesBits;
  nes_frame(true);
  VideoPipe::present();
  static int16_t samples[Audio::SAMPLE_RATE / REFRESH + 2];
  sampleAcc += Audio::SAMPLE_RATE;
  int n = sampleAcc / REFRESH;
  sampleAcc -= n * REFRESH;
  apu_process(samples, n);
  Audio::writeFrame(samples, n);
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
