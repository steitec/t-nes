// t-NES: file names on the SD card (GPL-3.0)
#pragma once
#include <string>

constexpr const char *ROM_DIR = "/sd/nes";

// replaces the extension after the last '.' of the last path component; without a '.' it appends
std::string replaceExtension(const std::string &path, const char *ext);
std::string savPath(const std::string &rom);              // <name>.sav
std::string savBakPath(const std::string &rom);           // <name>.sav.bak
std::string statePath(const std::string &rom, int slot);  // <name>.ss0 .. .ss3; "" for other slots
std::string tmpPath(const std::string &file);             // file + ".tmp"
