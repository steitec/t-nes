// t-NES: USB upload protocol, hardware-free part (GPL-3.0)
#include "UploadCmd.h"
#include <cstdlib>

uint32_t crc32Update(uint32_t crc, const uint8_t *p, size_t n) {
  crc = ~crc;
  while (n--) {
    crc ^= *p++;
    for (int k = 0; k < 8; k++) {
      crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
    }
  }
  return ~crc;
}

bool uploadNameValid(const std::string &n) {
  return !n.empty() && n.size() <= 200 && n.find('/') == std::string::npos &&
         n.find('\\') == std::string::npos && n != "." && n != "..";
}

static bool parseUint(const std::string &s, int base, uint32_t &out) {
  if (s.empty()) {
    return false;
  }
  char *end = nullptr;
  unsigned long v = strtoul(s.c_str(), &end, base);
  if (*end != '\0') {
    return false;
  }
  out = (uint32_t)v;
  return true;
}

UploadCmd parseUploadLine(const std::string &line) {
  UploadCmd c;
  if (line == "NESLS") {
    c.kind = UploadCmd::List;
  } else if (line == "NESSHOT") {
    c.kind = UploadCmd::Shot;
  } else if (line.rfind("NESKEY ", 0) == 0) {
    std::string rest = line.substr(7);
    size_t sp = rest.find(' ');
    std::string list = rest.substr(0, sp);
    uint32_t ms = 100;
    if (sp != std::string::npos && (!parseUint(rest.substr(sp + 1), 10, ms) || ms > 10000)) {
      return c;
    }
    size_t pos = 0;
    while (pos <= list.size()) {
      size_t comma = list.find(',', pos);
      if (comma == std::string::npos) comma = list.size();
      uint32_t k;
      if (!parseUint(list.substr(pos, comma - pos), 10, k) || k > 34) {
        return c;
      }
      c.keys.push_back((uint8_t)k);
      pos = comma + 1;
    }
    c.size = ms;
    c.kind = UploadCmd::Key;
  } else if (line.rfind("NESNAV ", 0) == 0) {
    std::string d = line.substr(7);
    c.nav = d == "up" ? Nav::Up : d == "down" ? Nav::Down : d == "left" ? Nav::Left : d == "right" ? Nav::Right
          : d == "click" ? Nav::Click : Nav::None;
    if (c.nav != Nav::None) {
      c.kind = UploadCmd::NavCmd;
    }
  } else if (line.rfind("NESRM ", 0) == 0) {
    c.kind = UploadCmd::Remove;
    c.name = line.substr(6);
  } else if (line.rfind("NESPUT ", 0) == 0) {
    size_t a = line.find(' ', 7);
    size_t b = a == std::string::npos ? a : line.find(' ', a + 1);
    if (b == std::string::npos) {
      return c;
    }
    if (!parseUint(line.substr(7, a - 7), 10, c.size) ||
        !parseUint(line.substr(a + 1, b - a - 1), 16, c.crc)) {
      return c;
    }
    c.name = line.substr(b + 1);
    c.kind = UploadCmd::Put;
  }
  return c;
}
