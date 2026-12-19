// t-NES: settings in NVS (GPL-3.0)
#include "Settings.h"
#include "board/TDeckBoard.h"
#include <Preferences.h>
#include <TBootApi.h>

static const char *ns() { return TDeckBoard::underTBoot() ? tbootNvsNamespace() : "tnes"; }

static uint8_t validSleep(uint8_t m) { return (m == 0 || m == 1 || m == 5 || m == 10) ? m : 5; }

Settings loadSettings() {
  Settings s;
  Preferences p;
  if (!p.begin(ns(), true)) {
    return s; // namespace not created yet: defaults
  }
  s.volume = p.getUChar("vol", s.volume);
  if (s.volume > 10) {
    s.volume = 6;
  }
  s.sleepMin = validSleep(p.getUChar("sleep", s.sleepMin));
  s.kbLight = tbootSanitizeKbLevel(p.getUChar("light", s.kbLight));
  s.fastDisplay = p.getBool("fastlcd", s.fastDisplay);
  uint8_t blob[8];
  if (p.getBytesLength("keys") == sizeof(blob) && p.getBytes("keys", blob, sizeof(blob)) == sizeof(blob)) {
    KeyMap k;
    if (k.fromBlob(blob, sizeof(blob))) {
      s.keys = k;
    }
  }
  p.end();
  return s;
}

void saveSettings(const Settings &s) {
  Preferences p;
  if (!p.begin(ns(), false)) {
    return;
  }
  p.putUChar("vol", s.volume);
  p.putUChar("sleep", s.sleepMin);
  p.putUChar("light", s.kbLight);
  p.putBool("fastlcd", s.fastDisplay);
  uint8_t blob[8];
  s.keys.toBlob(blob);
  p.putBytes("keys", blob, sizeof(blob));
  p.end();
}

uint8_t effectiveSleepMin(const Settings &s) {
  return TDeckBoard::underTBoot() ? tbootSleepMinutes() : s.sleepMin;
}

uint8_t effectiveKbLight(const Settings &s) {
  return TDeckBoard::underTBoot() ? tbootKbLightLevel() : s.kbLight;
}
