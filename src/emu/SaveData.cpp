// t-NES: battery RAM and save states (GPL-3.0)
#include "SaveData.h"
#include "../hw/Storage.h"
#include "NesRunner.h"
#include "Paths.h"
#include "SramWatch.h"
#include "TimeSource.h"
#include <Arduino.h>
#include <cstdio>
#include <sys/stat.h>

static const char *TAG = "save";
static SramWatch watch;

namespace SaveData {

void onGameLoaded() {
  uint8_t *sram = runner.sram();
  size_t n = runner.sramSize();
  if (sram && n) {
    std::string sav = savPath(runner.romPath());
    FILE *f = fopen(sav.c_str(), "rb");
    if (f) {
      size_t got = fread(sram, 1, n, f);
      fclose(f);
      ESP_LOGI(TAG, "read %s (%u of %u bytes)", sav.c_str(), (unsigned)got, (unsigned)n);
    }
  }
  watch.reset(sram, n);
}

void tick(uint32_t frame) {
  if (frame % 30 != 0) {
    return;
  }
  uint8_t *sram = runner.sram();
  size_t n = runner.sramSize();
  if (watch.poll(sram, n, millis())) {
    Storage::writeAsync(savPath(runner.romPath()), std::vector<uint8_t>(sram, sram + n));
  }
}

bool flushSram() {
  uint8_t *sram = runner.sram();
  size_t n = runner.sramSize();
  if (!sram || !n) {
    return true;
  }
  watch.poll(sram, n, millis()); // notices a change of the last moment
  if (!watch.dirty()) {
    return true;
  }
  bool ok = Storage::writeNow(savPath(runner.romPath()), sram, n);
  if (ok) {
    watch.reset(sram, n);
  }
  return ok;
}

bool saveState(int slot) {
  std::string path = statePath(runner.romPath(), slot);
  if (path.empty()) {
    return false;
  }
  std::string tmp = tmpPath(path);
  Storage::flush();
  bool ok = runner.saveState(tmp) && Storage::replaceWith(tmp, path);
  if (!ok) {
    remove(tmp.c_str());
  }
  ESP_LOGI(TAG, "save state %d: %s", slot, ok ? "ok" : "FAILED");
  return ok;
}

bool loadState(int slot) {
  std::string path = statePath(runner.romPath(), slot);
  if (path.empty() || !Storage::exists(path)) {
    return false;
  }
  std::string sav = savPath(runner.romPath());
  if (runner.sram() && Storage::exists(sav)) {
    flushSram(); // the newest battery save is what goes into the backup
    if (!Storage::copyFile(sav, savBakPath(runner.romPath()))) {
      ESP_LOGE(TAG, "backup of %s failed: state not loaded", sav.c_str());
      return false;
    }
  }
  bool ok = runner.loadState(path);
  uint8_t *sram = runner.sram();
  if (ok && sram) {
    Storage::writeNow(sav, sram, runner.sramSize());
    watch.reset(sram, runner.sramSize());
  }
  ESP_LOGI(TAG, "load state %d: %s", slot, ok ? "ok" : "FAILED");
  return ok;
}

SlotInfo slotInfo(int slot) {
  SlotInfo info{SlotState::Empty, false, {}};
  struct stat st;
  std::string path = statePath(runner.romPath(), slot);
  if (path.empty() || stat(path.c_str(), &st) != 0) {
    return info;
  }
  info.state = SlotState::Used;
  time_t t = st.st_mtime;
  localtime_r(&t, &info.when);
  info.timeValid = timeValid(info.when.tm_year + 1900);
  return info;
}

} // namespace SaveData
