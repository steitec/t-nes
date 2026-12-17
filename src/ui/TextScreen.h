// t-NES: 40x30 text grid (8x8 font) on the 320x240 display (GPL-3.0)
#pragma once
#include <cstdint>

class TextScreen {
public:
  static constexpr int COLS = 40, ROWS = 30;
  void clear(uint16_t bg);
  // UTF-8 text from (col,row); cut at the right edge
  void text(int col, int row, const char *utf8, uint16_t fg, uint16_t bg);
  // whole row in bg (keeps no text): for selection bars, call text() after it
  void bar(int row, uint16_t bg);
  void flush();                       // changed rows to the display
  void invalidate();                  // next flush draws every row
  void shownLine(int y, uint16_t *out) const; // pixels of display line y as shown (RGB565, for screenshots)

private:
  struct Cell {
    uint32_t cp;
    uint16_t fg, bg;
    bool operator!=(const Cell &o) const { return cp != o.cp || fg != o.fg || bg != o.bg; }
  };
  void drawRow(int row);
  Cell cells[ROWS][COLS] = {};
  Cell shown[ROWS][COLS] = {};
  bool dirtyAll = true;
};

extern TextScreen screen;

// colours (RGB565)
constexpr uint16_t COL_BG = 0x0000, COL_FG = 0xFFFF, COL_DIM = 0x8410,
                   COL_TITLE = 0xFD20, COL_BAR = 0x2A7F, COL_WARN = 0xF800;
