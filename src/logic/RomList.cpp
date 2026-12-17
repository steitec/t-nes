// t-NES: game list from the file names in /nes/ (GPL-3.0)
#include "RomList.h"
#include "TextFit.h"
#include <algorithm>
#include <cctype>

static std::string lower(const std::string &s) {
  std::string r = s;
  for (char &c : r) {
    c = (char)std::tolower((unsigned char)c);
  }
  return r;
}

std::vector<RomEntry> buildRomList(const std::vector<std::string> &names, size_t maxEntries) {
  std::vector<RomEntry> out;
  for (const std::string &n : names) {
    if (n.size() <= 4 || n[0] == '.' || lower(n.substr(n.size() - 4)) != ".nes") {
      continue;
    }
    std::string d = n.substr(0, n.size() - 4);
    std::replace(d.begin(), d.end(), '_', ' ');
    out.push_back({n, fitText(d, 38)});
  }
  std::sort(out.begin(), out.end(), [](const RomEntry &a, const RomEntry &b) {
    return lower(a.display) < lower(b.display);
  });
  if (out.size() > maxEntries) {
    out.resize(maxEntries);
  }
  return out;
}
