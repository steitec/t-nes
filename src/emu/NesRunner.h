// t-NES: one NES game, driven frame by frame (GPL-3.0)
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

class NesRunner {
public:
  bool load(const std::string &romPath); // false on error, see lastError()
  bool loaded() const { return machine != nullptr; }
  void step(uint8_t nesBits);            // input, one frame, its sound (blocks: paces the game)
  void reset();                          // soft reset (like the console's reset button)
  void unload();
  uint8_t *sram();                       // battery RAM, nullptr without battery
  size_t sramSize();
  bool saveState(const std::string &path);
  bool loadState(const std::string &path);
  const std::string &romPath() const { return rom; }
  const char *lastError() const { return error; }

private:
  void *machine = nullptr; // nes_t*
  std::string rom;
  const char *error = "";
  uint32_t sampleAcc = 0;  // samples per frame: 32000 / 60 = 533.33
};

extern NesRunner runner;
