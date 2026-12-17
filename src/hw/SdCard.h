// t-NES: SD card on the SPI bus shared with the display, mounted at /sd (GPL-3.0)
#pragma once
#include <string>
#include <vector>

namespace SdCard {
bool begin();                                     // after Display::begin() (LCDspi)
bool ok();
std::vector<std::string> list(const char *dir);   // file names (no folders) in a VFS path like "/sd/nes"
} // namespace SdCard
