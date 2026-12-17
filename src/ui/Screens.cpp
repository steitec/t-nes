// t-NES: text screens (GPL-3.0)
#include "Screens.h"
#include "../board/TDeckBoard.h"
#include "../hw/Keyboard.h"
#include "../hw/Trackball.h"
#include "KeyNames.h"
#include "TextFit.h"
#include "TextScreen.h"
#include <Arduino.h>

std::function<void()> uiIdle;

static constexpr int FIRST_ROW = 2, LAST_ROW = 26, FOOTER_ROW = 29;
static constexpr int PAGE = LAST_ROW - FIRST_ROW + 1;

// key numbers used for menus (fixed, independent of the game mapping)
static constexpr uint8_t KEY_W = 1, KEY_A = 3, KEY_S = 8, KEY_D = 9, KEY_ENTER = 24;

Ui pollUi() {
  switch (trackball.take()) {
  case Nav::Up: return Ui::Up;
  case Nav::Down: return Ui::Down;
  case Nav::Left: return Ui::Left;
  case Nav::Right: return Ui::Right;
  case Nav::Click: return Ui::Ok;
  default: break;
  }
  switch (keyboard.takeNewPress()) {
  case KEY_W: return Ui::Up;
  case KEY_S: return Ui::Down;
  case KEY_A: return Ui::Left;
  case KEY_D: return Ui::Right;
  case KEY_ENTER: return Ui::Ok;
  case KEY_BACKSPACE: return Ui::Back;
  default: break;
  }
  return Ui::None;
}

// Ui::None only when refresh() says the screen is outdated
static Ui waitUi(const std::function<bool()> &refresh = nullptr) {
  while (true) {
    Ui u = pollUi();
    if (u != Ui::None) {
      return u;
    }
    if (refresh && refresh()) {
      return Ui::None;
    }
    if (uiIdle) {
      uiIdle();
    }
    delay(20);
  }
}

static void header(const std::string &title) {
  screen.clear(COL_BG);
  screen.text(0, 0, fitText(title, 32).c_str(), COL_TITLE, COL_BG);
  uint16_t mv = TDeckBoard::batteryMv();
  if (mv > 0) {
    char b[12];
    snprintf(b, sizeof(b), "%u.%02u V", mv / 1000, (mv % 1000) / 10);
    screen.text(TextScreen::COLS - (int)strlen(b), 0, b, COL_DIM, COL_BG);
  }
}

static void footer(const char *text) { screen.text(0, FOOTER_ROW, text, COL_DIM, COL_BG); }

int listScreen(const std::string &title, const std::function<std::vector<ListItem>()> &items, int sel,
               const std::function<bool(int, int)> &leftRight, bool backAllowed,
               const std::function<bool()> &refresh) {
  std::vector<ListItem> list = items();
  if (list.empty()) {
    return -1;
  }
  auto firstEnabled = [&](int from, int dir) {
    for (int i = from; i >= 0 && i < (int)list.size(); i += dir) {
      if (list[i].enabled) {
        return i;
      }
    }
    return -1;
  };
  if (sel < 0 || sel >= (int)list.size() || !list[sel].enabled) {
    sel = firstEnabled(0, 1);
  }
  screen.invalidate();
  while (true) {
    header(title);
    int top = sel < 0 ? 0 : (sel / PAGE) * PAGE;
    for (int i = top; i < (int)list.size() && i < top + PAGE; i++) {
      int row = FIRST_ROW + i - top;
      bool on = i == sel;
      uint16_t bg = on ? COL_BAR : COL_BG;
      if (on) {
        screen.bar(row, COL_BAR);
      }
      screen.text(1, row, fitText(list[i].text, TextScreen::COLS - 2).c_str(),
                  !list[i].enabled ? COL_DIM : list[i].color ? list[i].color : COL_FG, bg);
    }
    if ((int)list.size() > PAGE) {
      char p[16];
      snprintf(p, sizeof(p), "Seite %d/%d", top / PAGE + 1, ((int)list.size() + PAGE - 1) / PAGE);
      screen.text(TextScreen::COLS - (int)strlen(p), 27, p, COL_DIM, COL_BG);
    }
    footer(backAllowed ? "W/S w\xC3\xA4hlen  Enter OK  L\xC3\xB6schen zur\xC3\xBC" "ck" : "W/S w\xC3\xA4hlen  Enter OK");
    screen.flush();
    Ui u = waitUi(refresh);
    if (u == Ui::None) {
      return LIST_REFRESH;
    }
    if (u == Ui::Back && backAllowed) {
      return -1;
    }
    if (u == Ui::Ok && sel >= 0) {
      return sel;
    }
    if (u == Ui::Up || u == Ui::Down) {
      int dir = u == Ui::Up ? -1 : 1;
      int n = firstEnabled(sel + dir, dir);
      if (n >= 0) {
        sel = n;
      }
    } else if (u == Ui::Left || u == Ui::Right) {
      int dir = u == Ui::Left ? -1 : 1;
      if (leftRight && sel >= 0 && leftRight(sel, dir)) {
        list = items();
      } else if ((int)list.size() > PAGE) {
        int target = std::max(0, std::min((int)list.size() - 1, sel + dir * PAGE));
        int n = firstEnabled(target, dir < 0 ? 1 : -1);
        if (n >= 0) {
          sel = n;
        }
      }
    }
  }
}

void messageScreen(const std::string &title, const std::vector<std::string> &lines, bool waitForOk) {
  header(title);
  int row = FIRST_ROW;
  for (const std::string &l : lines) {
    for (const std::string &w : wrapText(l, TextScreen::COLS)) {
      if (row <= LAST_ROW) {
        screen.text(0, row++, w.c_str(), COL_FG, COL_BG);
      }
    }
  }
  if (waitForOk) {
    footer("Weiter mit Klick oder Enter");
  }
  screen.invalidate();
  screen.flush();
  if (waitForOk) {
    while (true) {
      Ui u = waitUi();
      if (u == Ui::Ok || u == Ui::Back) {
        return;
      }
    }
  }
}

void firmwareNotice(KbFirmware fw) {
  const char *detected = fw == KbFirmware::OriginalRaw ? "Erkannt: Original-Firmware (Raw-Modus)"
                         : fw == KbFirmware::OriginalChars
                             ? "Erkannt: Original-Firmware (nur Zeichen) \xE2\x80\x93 Spiele sind so nicht richtig spielbar."
                             : "Erkannt: keine Tastatur";
  header("t-NES");
  int row = FIRST_ROW;
  for (const std::string &w : wrapText("Alte/nicht kompatible Tastatur-Firmware erkannt.", TextScreen::COLS)) {
    screen.text(0, row++, w.c_str(), COL_WARN, COL_BG);
  }
  row++;
  for (const char *l : {"F\xC3\xBCr t-NES wird die T-Keyboard-Firmware ben\xC3\xB6tigt: github.com/steitec/t-keyboard",
                        detected}) {
    for (const std::string &w : wrapText(l, TextScreen::COLS)) {
      screen.text(0, row++, w.c_str(), COL_FG, COL_BG);
    }
    row++;
  }
  footer("Weiter mit Klick oder Enter");
  screen.invalidate();
  screen.flush();
  while (true) {
    Ui u = waitUi();
    if (u == Ui::Ok) {
      return;
    }
  }
}

bool keyMapScreen(KeyMap &keys) {
  bool changed = false;
  int sel = 0;
  constexpr int N = (int)NesButton::Count;
  while (true) {
    auto items = [&]() {
      std::vector<ListItem> v;
      for (int b = 0; b < N; b++) {
        v.push_back({std::string(buttonName((NesButton)b)) + ": " + keyName(keys.key[b])});
      }
      v.push_back({"Standard wiederherstellen"});
      v.push_back({"Zur\xC3\xBC" "ck"});
      return v;
    };
    sel = listScreen("Tastenbelegung", items, sel);
    if (sel < 0 || sel == N + 1) {
      return changed;
    }
    if (sel == N) {
      keys = KeyMap::defaults();
      changed = true;
      continue;
    }
    // wait for the key
    keyboard.releaseAll();
    int row = FIRST_ROW + sel;
    screen.bar(row, COL_TITLE);
    screen.text(1, row, (std::string(buttonName((NesButton)sel)) + ": Taste dr\xC3\xBC" "cken\xE2\x80\xA6").c_str(), COL_BG, COL_TITLE);
    screen.text(0, FOOTER_ROW, "Klick = abbrechen                       ", COL_DIM, COL_BG);
    screen.flush();
    while (true) {
      if (trackball.take() == Nav::Click) {
        break;
      }
      uint8_t k = keyboard.takeNewPress();
      if (k != KEY_NONE) {
        keys.assign((NesButton)sel, k);
        changed = true;
        break;
      }
      if (uiIdle) {
        uiIdle();
      }
      delay(20);
    }
    keyboard.releaseAll();
  }
}

std::string volumeText(uint8_t v) { return std::to_string(v); }

std::string sleepText(uint8_t m) { return m == 0 ? "aus" : std::to_string(m) + " min"; }

std::string lightText(uint8_t level) {
  static const char *names[] = {"aus", "niedrig", "mittel", "hoch"};
  return level < 4 ? names[level] : "?";
}
