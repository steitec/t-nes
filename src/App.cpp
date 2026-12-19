// t-NES: start -> notice -> game list -> game -> menu ... (GPL-3.0)
#include "App.h"
#include "IdleTimer.h"
#include "MenuModel.h"
#include "Paths.h"
#include "RomList.h"
#include "Settings.h"
#include "SlotLabel.h"
#include "board/TDeckBoard.h"
#include "emu/NesRunner.h"
#include "emu/SaveData.h"
#include "emu/VideoPipe.h"
#include "hw/Audio.h"
#include "hw/Clock.h"
#include "hw/Display.h"
#include "hw/Keyboard.h"
#include "hw/SdCard.h"
#include "hw/Storage.h"
#include "hw/Trackball.h"
#include "hw/UsbUpload.h"
#include "ui/Screens.h"
#include "ui/TextScreen.h"
#include <Arduino.h>
#include <TBootApi.h>
#include <TBootKeyboard.h>
#include <esp_app_desc.h>

static const char *TAG = "app";
static constexpr int GAMES_FIRST = 2;            // game list: settings, gap, games
static constexpr uint16_t COL_SETTINGS = 0x07FF; // cyan
static Settings settings;
static uint32_t wokeMs = 0;  // start of the game, wake-up: counts as activity
static bool inGame = false;

static void applyLight() { keyboard.setLight(tbootKbLightDuty(effectiveKbLight(settings))); }

// --- sleep ------------------------------------------------------------------

static void sleepNow() {
  ESP_LOGI(TAG, "sleep");
  if (inGame) {
    SaveData::flushSram();
    VideoPipe::pause(true);
    Audio::silence();
  }
  Display::sleep(true);
  keyboard.sleep(true);
  trackball.ignoreHeldClick();
  while (trackball.take() != Nav::Click) {
    delay(30);
  }
  keyboard.sleep(false);
  applyLight();
  keyboard.releaseAll();
  Display::sleep(false);
  wokeMs = millis();
  ESP_LOGI(TAG, "awake");
  if (inGame) {
    VideoPipe::pause(false);
  } else {
    screen.invalidate();
    screen.flush();
  }
}

static void checkSleep() {
  uint32_t now = millis();
  uint32_t last = latestActivity(now, keyboard.lastActivityMs(), trackball.lastActivityMs(), wokeMs);
  if (shouldSleep(now, last, effectiveSleepMin(settings), keyboard.held() != 0 || trackball.buttonDown())) {
    sleepNow();
  }
}

// --- leaving ----------------------------------------------------------------

[[noreturn]] static void powerOff() {
  SaveData::flushSram();
  Storage::flush();
  keyboard.setLight(0);
  TDeckBoard::powerOff();
}

[[noreturn]] static void backToTBoot() {
  SaveData::flushSram();
  Storage::flush();
  keyboard.characterMode();
  tbootReturnToLauncher();
  esp_restart(); // only if there is no factory partition
}

// --- settings ---------------------------------------------------------------

static void settingsScreen() {
  bool tb = TDeckBoard::underTBoot();
  auto menu = settingsMenu(tb);
  int sel = 0;
  bool changed = false;
  while (true) {
    auto items = [&]() {
      std::vector<ListItem> v;
      for (SettingsItem s : menu) {
        std::string t = settingsLabel(s);
        if (s == SettingsItem::Volume) t += ": " + volumeText(settings.volume);
        if (s == SettingsItem::Display) t += settings.fastDisplay ? ": fast (60 fps)" : ": safe (30 fps)";
        if (s == SettingsItem::Sleep) t += ": " + sleepText(settings.sleepMin);
        if (s == SettingsItem::KbLight) t += ": " + lightText(settings.kbLight);
        v.push_back({t});
      }
      return v;
    };
    auto leftRight = [&](int i, int dir) {
      switch (menu[i]) {
      case SettingsItem::Volume:
        settings.volume = (uint8_t)std::max(0, std::min(10, settings.volume + dir));
        Audio::setVolume(settings.volume);
        break;
      case SettingsItem::Display:
        settings.fastDisplay = !settings.fastDisplay;
        Display::setFast(settings.fastDisplay);
        break;
      case SettingsItem::Sleep:
        settings.sleepMin = tbootNextSleepMinutes(settings.sleepMin, dir);
        break;
      case SettingsItem::KbLight:
        settings.kbLight = (uint8_t)((settings.kbLight + (dir < 0 ? 3 : 1)) % 4);
        applyLight();
        break;
      default:
        return false;
      }
      changed = true;
      return true;
    };
    sel = listScreen("Settings", items, sel, leftRight);
    if (sel < 0 || menu[sel] == SettingsItem::Back) {
      break;
    }
    if (menu[sel] == SettingsItem::Keys) {
      changed |= keyMapScreen(settings.keys);
    } else {
      leftRight(sel, 1); // OK also steps the value
    }
  }
  if (changed) {
    saveSettings(settings);
  }
}

// --- save slots -------------------------------------------------------------

// returns the slot, -1 = back
static int slotScreen(bool loading) {
  auto items = [&]() {
    std::vector<ListItem> v;
    for (int s = 0; s < 4; s++) {
      SaveData::SlotInfo si = SaveData::slotInfo(s);
      v.push_back({slotLabel(s, si.state, si.timeValid, si.when.tm_mday, si.when.tm_mon + 1, si.when.tm_hour,
                             si.when.tm_min),
                   !loading || si.state == SlotState::Used});
    }
    return v;
  };
  auto v = items();
  bool any = false;
  for (auto &i : v) any |= i.enabled;
  if (!any) {
    messageScreen(menuLabel(MenuItem::LoadState), {"No saved state yet."}, true);
    return -1;
  }
  return listScreen(loading ? menuLabel(MenuItem::LoadState) : menuLabel(MenuItem::SaveState), items, 0);
}

// --- in-game menu -----------------------------------------------------------

enum class GameExit : uint8_t { Continue, GameList };

static GameExit gameMenuScreen() {
  VideoPipe::pause(true);
  Audio::silence();
  keyboard.releaseAll();
  SaveData::flushSram();
  bool tb = TDeckBoard::underTBoot();
  auto menu = gameMenu(tb);
  int sel = 0;
  bool changed = false;
  GameExit exit = GameExit::Continue;
  while (true) {
    auto items = [&]() {
      std::vector<ListItem> v;
      for (MenuItem m : menu) {
        std::string t = menuLabel(m);
        if (m == MenuItem::Volume) t += ": " + volumeText(settings.volume);
        v.push_back({t});
      }
      return v;
    };
    auto leftRight = [&](int i, int dir) {
      if (menu[i] != MenuItem::Volume) {
        return false;
      }
      settings.volume = (uint8_t)std::max(0, std::min(10, settings.volume + dir));
      Audio::setVolume(settings.volume);
      changed = true;
      return true;
    };
    std::string title = runner.romPath().substr(runner.romPath().rfind('/') + 1);
    title = title.substr(0, title.rfind('.'));
    sel = listScreen(title, items, sel, leftRight);
    MenuItem m = sel < 0 ? MenuItem::Continue : menu[sel];
    bool leave = true;
    switch (m) {
    case MenuItem::Continue:
      break;
    case MenuItem::SaveState: {
      int slot = slotScreen(false);
      if (slot < 0) {
        leave = false;
        break;
      }
      messageScreen("Saving\xE2\x80\xA6", {}, false);
      if (!SaveData::saveState(slot)) {
        messageScreen("Error", {"Could not save the state."}, true);
        leave = false;
      }
      break;
    }
    case MenuItem::LoadState: {
      int slot = slotScreen(true);
      if (slot < 0) {
        leave = false;
        break;
      }
      messageScreen("Loading\xE2\x80\xA6", {}, false);
      if (!SaveData::loadState(slot)) {
        messageScreen("Error", {"Could not load the state."}, true);
        leave = false;
      }
      break;
    }
    case MenuItem::Volume:
      leftRight(sel, 1);
      leave = false;
      break;
    case MenuItem::Keys:
      changed |= keyMapScreen(settings.keys);
      leave = false;
      break;
    case MenuItem::Reset:
      runner.reset();
      break;
    case MenuItem::GameList:
      exit = GameExit::GameList;
      break;
    case MenuItem::PowerOff:
      if (changed) saveSettings(settings);
      powerOff();
    case MenuItem::BackToTBoot:
      if (changed) saveSettings(settings);
      backToTBoot();
    default:
      break;
    }
    if (leave) {
      break;
    }
  }
  if (changed) {
    saveSettings(settings);
  }
  keyboard.releaseAll();
  if (exit == GameExit::Continue) {
    VideoPipe::pause(false);
  }
  return exit;
}

// --- game -------------------------------------------------------------------

static void playGame(const std::string &path) {
  messageScreen("t-NES", {"Loading\xE2\x80\xA6"}, false);
  Clock::abort();
  Storage::flush();
  if (!runner.load(path)) {
    messageScreen("Error", {runner.lastError()}, true);
    return;
  }
  SaveData::onGameLoaded();
  inGame = true;
  keyboard.releaseAll();
  wokeMs = millis();
  VideoPipe::pause(false);
  uint32_t frame = 0;
  while (true) {
    HeldKeys held = keyboard.held();
    Nav n = trackball.take();
    if (n == Nav::Click || menuChord(held)) {
      if (gameMenuScreen() == GameExit::GameList) {
        break;
      }
      continue;
    }
    runner.step(settings.keys.nesBits(held));
    SaveData::tick(++frame);
    if (frame % 30 == 0) {
      checkSleep();
    }
  }
  SaveData::flushSram();
  inGame = false;
  runner.unload();
  Storage::flush();
}

// --- game list --------------------------------------------------------------

[[noreturn]] static void gameList() {
  int sel = 0;
  while (true) {
    unsigned uploads = UsbUpload::generation();
    std::vector<RomEntry> roms;
    const char *problem = nullptr;
    if (!SdCard::ok()) {
      problem = "No SD card found (insert it and restart).";
    } else {
      roms = buildRomList(SdCard::list(ROM_DIR));
      if (roms.empty()) {
        problem = "No games found in /nes/.";
      }
    }
    auto items = [&]() {
      std::vector<ListItem> v;
      v.push_back({menuLabel(MenuItem::Settings), true, COL_SETTINGS});
      v.push_back({"", false}); // gap between settings and games
      if (problem) {
        v.push_back({problem, false});
      }
      for (const RomEntry &r : roms) {
        v.push_back({r.display});
      }
      return v;
    };
    bool tb = TDeckBoard::underTBoot();
    // under T-Boot: back = return to T-Boot; rebuilt when games arrive over USB
    sel = listScreen("t-NES", items, sel, nullptr, tb, [&]() { return UsbUpload::generation() != uploads; });
    if (sel == LIST_REFRESH) {
      sel = 0;
      continue;
    }
    if (sel < 0) {
      backToTBoot();
    }
    if (sel == 0) {
      settingsScreen();
    } else if (!problem && sel >= GAMES_FIRST) {
      playGame(std::string(ROM_DIR) + "/" + roms[sel - GAMES_FIRST].file);
    }
  }
}

namespace App {

void run() {
  TDeckBoard::powerOn();
  ESP_LOGI(TAG, "t-NES %s, under T-Boot: %d", esp_app_get_description()->version, TDeckBoard::underTBoot());
  Display::begin();
  screen.clear(COL_BG);
  screen.flush();
  KbFirmware fw = keyboard.begin();
  trackball.begin();
  settings = loadSettings();
  Display::setFast(settings.fastDisplay);
  applyLight();
  uiIdle = checkSleep;
  wokeMs = millis();
  if (fw != KbFirmware::TKeyboard) {
    firmwareNotice(fw);
  }
  Audio::begin();
  Audio::setVolume(settings.volume);
  if (!VideoPipe::begin()) {
    messageScreen("Error", {"Not enough memory."}, true);
  }
  if (SdCard::begin()) {
    Storage::begin();
    Storage::recover(ROM_DIR);
    UsbUpload::begin();
  }
  Clock::begin();
  gameList();
}

} // namespace App
