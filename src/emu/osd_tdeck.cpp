// t-NES: the platform functions the nofrendo core calls (GPL-3.0)
// nofrendo's own loop (main_loop / nes_emulate / timer / gui) is not used:
// NesRunner drives the frames. Unused entry points are minimal stubs.
#include <Arduino.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <esp_heap_caps.h>
#include "Paths.h"
#include "VideoPipe.h"

extern "C" {
#include "noftypes.h"
#include "bitmap.h"
#include "nofconfig.h"
#include "osd.h"
#include "vid_drv.h"
#include "log.h"
#include "nes.h"
#include "nesstate.h"
}

// --- memory ---
extern "C" void *mem_alloc(int size, bool prefer_fast_memory) {
  void *p = nullptr;
  if (prefer_fast_memory) {
    p = heap_caps_malloc(size, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  }
  if (!p) {
    p = heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  }
  if (!p) {
    p = malloc(size);
  }
  if (p) {
    memset(p, 0, size);
  }
  return p;
}
extern "C" void *nes_mem_malloc(size_t size) { return mem_alloc((int)size, false); }
extern "C" void *nes_mem_calloc(size_t n, size_t size) { return mem_alloc((int)(n * size), false); }
extern "C" void nes_mem_free(void *p) { free(p); }

// --- ROM file (read whole by nes_rom.c) ---
static FILE *romFile = nullptr;
extern "C" int osd_rom_open(const char *path) {
  if (romFile) {
    fclose(romFile);
  }
  romFile = path ? fopen(path, "rb") : nullptr;
  return romFile ? 0 : -1;
}
extern "C" int osd_rom_read(void *dst, int len) {
  if (!romFile || !dst || len <= 0) {
    return -1;
  }
  return (int)fread(dst, 1, len, romFile);
}
extern "C" void osd_rom_close(void) {
  if (romFile) {
    fclose(romFile);
    romFile = nullptr;
  }
}

// --- file names ---
// must really replace the extension: with the name unchanged, .sav/.pal/.ssN
// would be the ROM itself
extern "C" char *osd_newextension(char *string, char *ext) {
  std::string r = replaceExtension(string, ext);
  strncpy(string, r.c_str(), PATH_MAX);
  string[PATH_MAX] = '\0';
  return string;
}
extern "C" void osd_fullname(char *fullname, const char *shortname) {
  strncpy(fullname, shortname, PATH_MAX);
  fullname[PATH_MAX] = '\0';
}
extern "C" int osd_makesnapname(char *filename, int len) { return -1; }

// --- sound: NesRunner pulls samples from the APU itself ---
extern "C" void osd_getsoundinfo(sndinfo_t *info) {
  info->sample_rate = 32000;
  info->bps = 16;
}
extern "C" void osd_setsound(void (*playfunc)(void *buffer, int length)) {}

// --- input: NesRunner sets the joypad itself ---
extern "C" void osd_getinput(void) {}
extern "C" void osd_getmouse(int *x, int *y, int *button) {
  *x = *y = *button = 0;
}

// --- video: VideoPipe ---
extern "C" bitmap_t *vid_getbuffer(void) { return VideoPipe::backBuffer(); }
extern "C" void osd_getvideoinfo(vidinfo_t *info) {
  info->default_width = NES_SCREEN_WIDTH;
  info->default_height = NES_SCREEN_HEIGHT;
  info->driver = nullptr;
}
extern "C" int vid_init(int width, int height, viddriver_t *osd_driver) { return 0; }
extern "C" void vid_shutdown(void) {}
extern "C" int vid_setmode(int width, int height) { return 0; }
extern "C" void vid_setpalette(rgb_t *pal) { VideoPipe::setPalette(pal); }
extern "C" void vid_flush(void) {}
extern "C" void osd_togglefullscreen(int code) {}

// --- system ---
extern "C" int osd_init(void) { return 0; }
extern "C" void osd_shutdown(void) {}
extern "C" int osd_main(int argc, char *argv[]) { return 0; }
extern "C" int osd_installtimer(int frequency, void *func, int funcsize, void *counter,
                                int countersize) {
  return 0;
}

// --- log ---
extern "C" int nofrendo_log_init(void) { return 0; }
extern "C" void nofrendo_log_shutdown(void) {}
// The core logs a lot while games run (e.g. "VRAM read at ..." about 50 times a
// second in Super Mario Bros. 3). Every line costs emulation time, so the core's
// log is only printed in debug builds (CORE_DEBUG_LEVEL >= 4).
#if CORE_DEBUG_LEVEL >= 4
static constexpr bool CORE_LOG = true;
#else
static constexpr bool CORE_LOG = false;
#endif
extern "C" int nofrendo_log_print(const char *s) {
  if (CORE_LOG && s) {
    Serial.print(s);
  }
  return 0;
}
extern "C" int nofrendo_log_printf(const char *format, ...) {
  if (!CORE_LOG) {
    return 0;
  }
  va_list args;
  va_start(args, format);
  int n = Serial.vprintf(format, args);
  va_end(args);
  return n;
}
extern "C" void nofrendo_log_assert(int expr, int line, const char *file, char *msg) {
  if (!expr) {
    Serial.printf("ASSERT FAILED: %s:%d %s\n", file ? file : "?", line, msg ? msg : "");
  }
}
