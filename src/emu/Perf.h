// t-NES: times for the frame rate log (GPL-3.0); only in builds with -DTNES_PERF
#pragma once
#ifdef TNES_PERF
#include <atomic>
#include <cstdint>
#include <esp_timer.h>

namespace Perf {
// sums in microseconds since the last log, written by the display task (core 0)
inline std::atomic<uint32_t> convertUs{0}, pushUs{0};
inline uint32_t now() { return (uint32_t)esp_timer_get_time(); }
} // namespace Perf
#endif
