// t-NES: SD card at /sd (GPL-3.0)
#include "SdCard.h"
#include "Display.h"
#include <SD.h>
#include <dirent.h>
#include <sys/stat.h>

static bool mounted = false;

namespace SdCard {

bool begin() {
  if (!mounted) {
    mounted = SD.begin(39, LCDspi, 20000000, "/sd");
  }
  return mounted;
}

bool ok() { return mounted; }

std::vector<std::string> list(const char *dir) {
  std::vector<std::string> names;
  DIR *d = opendir(dir);
  if (!d) {
    return names;
  }
  while (dirent *e = readdir(d)) {
    if (e->d_type != DT_DIR) {
      names.emplace_back(e->d_name);
    }
  }
  closedir(d);
  return names;
}

} // namespace SdCard
