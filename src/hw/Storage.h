// t-NES: atomic file writes on the SD card, in the background or blocking (GPL-3.0)
// Order: AtomicWritePlan (write <file>.tmp, fsync, remove <file>, rename).
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace Storage {
void begin();                                                   // storage task on core 0, priority 1
void recover(const char *dir);                                  // finish or drop *.tmp left by a power cut
void writeAsync(const std::string &path, std::vector<uint8_t> data);
bool writeNow(const std::string &path, const uint8_t *p, size_t n);
bool copyFile(const std::string &from, const std::string &to);  // atomic copy
bool replaceWith(const std::string &tmp, const std::string &path); // fsync tmp, remove path, rename tmp
void flush();                                                   // waits until the queue is empty
bool exists(const std::string &path);
} // namespace Storage
