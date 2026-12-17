// t-NES: text screens (GPL-3.0)
// Navigation everywhere: trackball, or W/S (A/D) + Enter on the keyboard; Backspace = back.
#pragma once
#include "KbDecode.h"
#include "KeyMap.h"
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

enum class Ui : uint8_t { None, Up, Down, Left, Right, Ok, Back };
Ui pollUi();

// called about every 20 ms while a screen waits for input (sleep check)
extern std::function<void()> uiIdle;

struct ListItem {
  std::string text;
  bool enabled = true;
  uint16_t color = 0; // 0 = normal text colour
};
// A list with a selection bar. Returns the chosen index, -1 for back (if allowed).
// leftRight(index, dir): change a value in place; return true if the items have to be rebuilt.
// Without leftRight (or when it returns false) left/right turn a page.
// refresh: polled while waiting; true = the items are outdated: returns LIST_REFRESH
constexpr int LIST_REFRESH = -2;
int listScreen(const std::string &title, const std::function<std::vector<ListItem>()> &items, int sel,
               const std::function<bool(int, int)> &leftRight = nullptr, bool backAllowed = true,
               const std::function<bool()> &refresh = nullptr);

void messageScreen(const std::string &title, const std::vector<std::string> &lines, bool waitForOk);
void firmwareNotice(KbFirmware fw); // waits for a click or Enter
// key mapping screen; returns true if the map changed
bool keyMapScreen(KeyMap &keys);

std::string volumeText(uint8_t v);
std::string sleepText(uint8_t minutes);
std::string lightText(uint8_t level);
