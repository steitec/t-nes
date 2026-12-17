// t-NES: copy games to /nes/ over USB (GPL-3.0); protocol as t-64's SerialUpload
#include "UsbUpload.h"
#include "Paths.h"
#include "SdCard.h"
#include "UploadCmd.h"
#include "../emu/VideoPipe.h"
#include "../ui/TextScreen.h"
#include <Arduino.h>
#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

static constexpr uint32_t DATA_TIMEOUT_MS = 5000;
static constexpr size_t CHUNK = 4096;
static std::atomic<unsigned> gen{0};

static void reply(const char *fmt, ...) {
  char buf[300];
  va_list a;
  va_start(a, fmt);
  vsnprintf(buf, sizeof(buf), fmt, a);
  va_end(a);
  Serial.printf("NES:%s\n", buf);
  Serial.flush();
}

static void cmdList() {
  DIR *d = opendir(ROM_DIR);
  while (d) {
    dirent *e = readdir(d);
    if (!e) {
      break;
    }
    if (e->d_type == DT_DIR) {
      continue;
    }
    struct stat st;
    std::string p = std::string(ROM_DIR) + "/" + e->d_name;
    reply("F %u %s", stat(p.c_str(), &st) == 0 ? (unsigned)st.st_size : 0u, e->d_name);
  }
  if (d) {
    closedir(d);
  }
  reply("END");
}

static void cmdRemove(const std::string &name) {
  if (!uploadNameValid(name)) {
    reply("ERR bad name");
    return;
  }
  std::string p = std::string(ROM_DIR) + "/" + name;
  bool ok = remove(p.c_str()) == 0;
  if (ok) gen++;
  reply(ok ? "OK" : "ERR remove failed");
}

static void cmdPut(const UploadCmd &c) {
  if (!uploadNameValid(c.name)) {
    reply("ERR bad name");
    return;
  }
  mkdir(ROM_DIR, 0777);
  std::string path = std::string(ROM_DIR) + "/" + c.name;
  std::string tmp = std::string(ROM_DIR) + "/.upload.tmp";
  FILE *f = fopen(tmp.c_str(), "wb");
  if (!f) {
    reply("ERR cannot create file (SD card?)");
    return;
  }
  reply("READY");
  static uint8_t buf[CHUNK];
  uint32_t got = 0, crc = 0, last = millis();
  bool ok = true;
  while (got < c.size) {
    size_t want = std::min<size_t>(CHUNK - (got % CHUNK), c.size - got);
    size_t n = Serial.readBytes(buf, want);
    if (n == 0) {
      if (millis() - last > DATA_TIMEOUT_MS) {
        break;
      }
      continue;
    }
    last = millis();
    crc = crc32Update(crc, buf, n);
    if (fwrite(buf, 1, n, f) != n) {
      ok = false;
      break;
    }
    got += n;
    if (got % CHUNK == 0 && got < c.size) {
      reply("ACK %u", (unsigned)got); // flow control: host sends the next chunk
    }
  }
  fflush(f);
  fsync(fileno(f));
  fclose(f);
  if (ok && got == c.size && crc == c.crc) {
    remove(path.c_str());
    ok = rename(tmp.c_str(), path.c_str()) == 0;
    if (ok) gen++;
  } else {
    remove(tmp.c_str());
  }
  if (got < c.size) {
    reply("ERR timeout after %u of %u bytes", (unsigned)got, (unsigned)c.size);
  } else if (crc != c.crc) {
    reply("ERR checksum mismatch");
  } else {
    reply(ok ? "OK" : "ERR write failed");
  }
}

// what the display shows now: the game picture or the text screen
static void cmdShot() {
  reply("SHOT 320 240");
  static uint16_t px[320];
  static char line[5 + 320 * 4 + 2];
  bool game = VideoPipe::showing();
  for (int y = 0; y < 240; y++) {
    if (game) {
      VideoPipe::shownLine(y, px);
    } else {
      screen.shownLine(y, px);
    }
    int n = snprintf(line, sizeof(line), "NES:D ");
    for (int x = 0; x < 320; x++) {
      n += snprintf(line + n, sizeof(line) - n, "%04x", px[x]);
    }
    Serial.println(line);
  }
  reply("END");
}

static void uploadTask(void *) {
  std::string line;
  while (true) {
    while (Serial.available()) {
      int ch = Serial.read();
      if (ch == '\n') {
        UploadCmd c = parseUploadLine(line);
        line.clear();
        if (!SdCard::ok() && c.kind != UploadCmd::None && c.kind != UploadCmd::Shot) {
          reply("ERR no SD card");
          continue;
        }
        switch (c.kind) {
        case UploadCmd::List: cmdList(); break;
        case UploadCmd::Put: cmdPut(c); break;
        case UploadCmd::Remove: cmdRemove(c.name); break;
        case UploadCmd::Shot: cmdShot(); break;
        default: break;
        }
      } else if (ch != '\r' && line.size() < 300) {
        line += (char)ch;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

namespace UsbUpload {
unsigned generation() { return gen.load(); }
void begin() { xTaskCreatePinnedToCore(uploadTask, "upload", 6144, nullptr, 1, nullptr, 0); }
} // namespace UsbUpload
