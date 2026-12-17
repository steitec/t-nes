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
