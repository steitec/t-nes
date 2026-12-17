// t-NES: game list from the file names in /nes/ (GPL-3.0)
#pragma once
#include <cstddef>
#include <string>
#include <vector>

struct RomEntry {
  std::string file;    // name on the card
  std::string display; // without ".nes", '_' -> ' ', at most 38 columns
};

// *.nes (case-insensitive), no dot files, sorted case-insensitive by display name
std::vector<RomEntry> buildRomList(const std::vector<std::string> &names, size_t maxEntries = 512);
