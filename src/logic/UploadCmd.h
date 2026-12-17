// t-NES: USB upload protocol, hardware-free part (GPL-3.0)
// Host -> device lines; device answers start with "NES:"
//   NESLS                            -> NES:F <size> <name> ... NES:END
//   NESPUT <size> <crc32hex> <name>  -> NES:READY, per 4096-byte chunk NES:ACK <bytes>, then NES:OK | NES:ERR <msg>
//   NESRM <name>                     -> NES:OK | NES:ERR <msg>
//   NESKEY <key>[,<key>...] [ms]    -> NES:OK  (presses keys 0..34 for ms, default 100, max 10000: remote control)
//   NESNAV up|down|left|right|click   -> NES:OK  (trackball step or click)
//   NESSHOT                          -> NES:SHOT 320 240, 240x NES:D <320 RGB565 as hex>, NES:END
// Files live in /nes/ on the SD card. Host tool: scripts/nes_upload.py
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "NavInput.h"

uint32_t crc32Update(uint32_t crc, const uint8_t *p, size_t n); // zlib-compatible, start with 0
bool uploadNameValid(const std::string &name);                  // no path parts, 1..200 chars

struct UploadCmd {
  enum Kind : uint8_t { None, List, Put, Remove, Shot, Key, NavCmd } kind = None;
  uint32_t size = 0, crc = 0;
  std::string name;
  std::vector<uint8_t> keys; // Key
  Nav nav = Nav::None;       // NavCmd
};
UploadCmd parseUploadLine(const std::string &line);
