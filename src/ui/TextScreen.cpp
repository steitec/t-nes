// t-NES: 40x30 text grid (GPL-3.0)
#include "TextScreen.h"
#include "../hw/Display.h"
#include "Font8x8.h"
#include "TextFit.h"
#include <string>

TextScreen screen;

void TextScreen::clear(uint16_t bg) {
  for (auto &row : cells) {
    for (auto &c : row) {
      c = {' ', COL_FG, bg};
    }
  }
}

void TextScreen::bar(int row, uint16_t bg) {
  if (row < 0 || row >= ROWS) {
    return;
  }
  for (auto &c : cells[row]) {
    c = {' ', COL_FG, bg};
  }
}

void TextScreen::text(int col, int row, const char *utf8, uint16_t fg, uint16_t bg) {
  if (row < 0 || row >= ROWS) {
    return;
  }
  for (uint32_t cp : utf8Decode(utf8)) {
    if (col >= COLS) {
      break;
    }
    if (col >= 0) {
      cells[row][col] = {cp, fg, bg};
    }
    col++;
  }
}

void TextScreen::invalidate() { dirtyAll = true; }

static const uint8_t ellipsisGlyph[8] = {0, 0, 0, 0, 0, 0, 0x49, 0}; // "…": three dots

void TextScreen::shownLine(int y, uint16_t *out) const {
  const Cell *row = shown[y / 8];
  for (int col = 0; col < COLS; col++) {
    const Cell &c = row[col];
    const uint8_t *g = c.cp == 0x2026 ? ellipsisGlyph : font8x8Glyph(c.cp);
    for (int x = 0; x < 8; x++) {
      out[col * 8 + x] = (g[y % 8] >> x) & 1 ? c.fg : c.bg;
    }
  }
}

void TextScreen::drawRow(int row) {
  static uint16_t px[Display::WIDTH * 8];
  for (int col = 0; col < COLS; col++) {
    const Cell &c = cells[row][col];
    uint16_t fg = panelColor(c.fg), bg = panelColor(c.bg);
    static const uint8_t ellipsis[8] = {0, 0, 0, 0, 0, 0, 0x49, 0}; // "…": three dots
    const uint8_t *g = c.cp == 0x2026 ? ellipsis : font8x8Glyph(c.cp);
    for (int y = 0; y < 8; y++) {
      uint16_t *p = px + y * Display::WIDTH + col * 8;
      for (int x = 0; x < 8; x++) {
        p[x] = (g[y] >> x) & 1 ? fg : bg;
      }
    }
    shown[row][col] = c;
  }
  Display::push(0, row * 8, Display::WIDTH, 8, px);
}

void TextScreen::flush() {
  for (int row = 0; row < ROWS; row++) {
    bool changed = dirtyAll;
    for (int col = 0; col < COLS && !changed; col++) {
      changed = cells[row][col] != shown[row][col];
    }
    if (changed) {
      drawRow(row);
    }
  }
  dirtyAll = false;
}
