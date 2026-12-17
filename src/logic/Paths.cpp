// t-NES: file names on the SD card (GPL-3.0)
#include "Paths.h"

std::string replaceExtension(const std::string &path, const char *ext) {
  size_t slash = path.find_last_of('/');
  size_t dot = path.find_last_of('.');
  size_t start = slash == std::string::npos ? 0 : slash + 1;
  if (dot == std::string::npos || dot < start) {
    return path + ext;
  }
  return path.substr(0, dot) + ext;
}

std::string savPath(const std::string &rom) { return replaceExtension(rom, ".sav"); }
std::string savBakPath(const std::string &rom) { return replaceExtension(rom, ".sav.bak"); }

std::string statePath(const std::string &rom, int slot) {
  if (slot < 0 || slot > 3) {
    return "";
  }
  char ext[5] = {'.', 's', 's', (char)('0' + slot), 0};
  return replaceExtension(rom, ext);
}

std::string tmpPath(const std::string &file) { return file + ".tmp"; }
