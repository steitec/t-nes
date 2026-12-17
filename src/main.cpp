// t-NES – NES emulator for the LilyGO T-Deck (GPL-3.0)
// Task 8 test main: starts the first game in /sd/nes (replaced by App in Task 12)
#include <Arduino.h>
#include <esp_app_desc.h>
#include <dirent.h>
#include "board/TDeckBoard.h"
#include "emu/NesRunner.h"
#include "emu/SaveData.h"
#include "hw/Storage.h"
#include "emu/VideoPipe.h"
#include "hw/Audio.h"
#include "hw/Clock.h"
#include "hw/Display.h"
#include "hw/Keyboard.h"
#include "hw/SdCard.h"
#include "hw/Trackball.h"
#include "hw/UsbUpload.h"
#include "ui/TextScreen.h"
#include "KeyMap.h"
#include "Settings.h"
#include "Paths.h"
#include "RomList.h"

static KeyMap keys = KeyMap::defaults();

static void message(const char *line1, const char *line2) {
  screen.clear(COL_BG);
  screen.text(0, 0, "t-NES", COL_TITLE, COL_BG);
  screen.text(0, 2, line1, COL_FG, COL_BG);
  screen.text(0, 3, line2, COL_DIM, COL_BG);
  screen.flush();
}

void setup() {
  Serial.setRxBufferSize(8192); // USB upload
  Serial.begin(115200);
  TDeckBoard::powerOn();
  delay(300);
  Serial.printf("t-NES %s underTBoot=%d\n", esp_app_get_description()->version,
                TDeckBoard::underTBoot() ? 1 : 0);
  {
    Settings st = loadSettings();
    Serial.printf("settings: vol %u sleep %u light %u up-key %u\n", st.volume, st.sleepMin, st.kbLight, st.keys.key[0]);
    Audio::setVolume(st.volume);
    keys = st.keys;
  }
  Display::begin();
  Clock::begin();
  keyboard.begin();
  trackball.begin();
  Serial.println("audio");
  Audio::begin();
  Serial.println("video");
  if (!VideoPipe::begin()) {
    message("Nicht genug Speicher", "");
    return;
  }
  Serial.println("sd");
  if (!SdCard::begin()) {
    message("Keine SD-Karte gefunden.", "");
    return;
  }
  UsbUpload::begin();
  Storage::begin();
  Storage::recover(ROM_DIR);
  for (auto &n : SdCard::list("/sd")) {
    Serial.printf("sd root file: %s\n", n.c_str());
  }
  {
    DIR *d = opendir("/sd");
    while (d) {
      dirent *e = readdir(d);
      if (!e) break;
      Serial.printf("sd root entry: %s type %d\n", e->d_name, e->d_type);
    }
    if (d) closedir(d);
  }
  auto roms = buildRomList(SdCard::list(ROM_DIR));
  Serial.printf("roms: %u\n", (unsigned)roms.size());
  for (auto &r : roms) {
    Serial.printf("rom: %s\n", r.file.c_str());
  }
  if (roms.empty()) {
    message("Keine Spiele in /nes/ gefunden.", "");
    return;
  }
  int pick = 0; // test main: prefers Zelda (battery RAM) for the save test
  for (size_t i = 0; i < roms.size(); i++) {
    if (roms[i].file.find("Zelda") != std::string::npos) pick = (int)i;
  }
  std::string path = std::string(ROM_DIR) + "/" + roms[pick].file;
  Serial.printf("heap internal %u psram %u\n", heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
  Clock::abort();
  if (!runner.load(path)) {
    message("Fehler:", runner.lastError());
    return;
  }
  SaveData::onGameLoaded();
  Serial.printf("loaded %s, sram %u\n", path.c_str(), (unsigned)runner.sramSize());
  VideoPipe::pause(false);
}

void loop() {
  if (!runner.loaded()) {
    delay(100);
    return;
  }
  static uint32_t frames = 0, t0 = millis(), busyUs = 0;
  uint32_t a = micros();
  runner.step(keys.nesBits(keyboard.held()));
  busyUs += micros() - a;
  frames++;
  static uint32_t frameNo = 0;
  SaveData::tick(++frameNo);
  if (frameNo == 20 * 60 || frameNo == 30 * 60) { // test: save state at 20 s, load it at 30 s
    VideoPipe::pause(true);
    Audio::silence();
    bool ok = frameNo == 20 * 60 ? SaveData::saveState(0) : SaveData::loadState(0);
    SaveData::SlotInfo si = SaveData::slotInfo(0);
    Serial.printf("state test %s: %d, label %s\n", frameNo == 20 * 60 ? "save" : "load", ok,
                  slotLabel(0, si.state, si.timeValid, si.when.tm_mday, si.when.tm_mon + 1,
                            si.when.tm_hour, si.when.tm_min).c_str());
    VideoPipe::pause(false);
  }
  if (millis() - t0 >= 5000) {
    static uint32_t lastPushed = 0;
    uint32_t p = VideoPipe::pushedFrames();
    Serial.printf("emu %.1f fps, shown %.1f fps, step %u us\n", frames * 1000.0 / (millis() - t0),
                  (p - lastPushed) * 1000.0 / (millis() - t0), (unsigned)(busyUs / frames));
    lastPushed = p;
    frames = 0;
    busyUs = 0;
    t0 = millis();
  }
}
