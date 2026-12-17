// t-NES: atomic file writes on the SD card (GPL-3.0)
#include "Storage.h"
#include "AtomicWritePlan.h"
#include "Paths.h"
#include <Arduino.h>
#include <atomic>
#include <cstdio>
#include <dirent.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *TAG = "storage";

struct Job {
  std::string *path;
  std::vector<uint8_t> *data;
};

static QueueHandle_t queue = nullptr;
static SemaphoreHandle_t fsLock = nullptr;   // one writer at a time
static std::atomic<int> pendingJobs{0};

static bool syncFile(const std::string &path) {
  FILE *f = fopen(path.c_str(), "r+b");
  if (!f) {
    return false;
  }
  bool ok = fsync(fileno(f)) == 0;
  fclose(f);
  return ok;
}

// the steps of atomicWritePlan(); tmp is already written when writeTmp is null
static bool atomicReplace(const std::string &path, const uint8_t *p, size_t n, bool writeTmp) {
  std::string tmp = tmpPath(path);
  for (FsOp op : atomicWritePlan()) {
    switch (op) {
    case FsOp::WriteTmp:
      if (writeTmp) {
        FILE *f = fopen(tmp.c_str(), "wb");
        if (!f) {
          return false;
        }
        bool ok = fwrite(p, 1, n, f) == n;
        ok = (fflush(f) == 0) && ok;
        ok = (fsync(fileno(f)) == 0) && ok;
        fclose(f);
        if (!ok) {
          remove(tmp.c_str());
          return false;
        }
      }
      break;
    case FsOp::Fsync:
      if (!writeTmp && !syncFile(tmp)) {
        remove(tmp.c_str());
        return false;
      }
      break;
    case FsOp::RemoveTarget:
      remove(path.c_str());
      break;
    case FsOp::RenameTmp:
      if (rename(tmp.c_str(), path.c_str()) != 0) {
        return false;
      }
      break;
    }
  }
  return true;
}

static void storageTask(void *) {
  Job job;
  while (true) {
    if (xQueueReceive(queue, &job, portMAX_DELAY) == pdTRUE) {
      xSemaphoreTake(fsLock, portMAX_DELAY);
      bool ok = atomicReplace(*job.path, job.data->data(), job.data->size(), true);
      xSemaphoreGive(fsLock);
      ESP_LOGI(TAG, "%s %s (%u bytes)", ok ? "wrote" : "FAILED", job.path->c_str(),
               (unsigned)job.data->size());
      delete job.path;
      delete job.data;
      pendingJobs--;
    }
  }
}

namespace Storage {

void begin() {
  if (queue) {
    return;
  }
  fsLock = xSemaphoreCreateMutex();
  queue = xQueueCreate(8, sizeof(Job));
  xTaskCreatePinnedToCore(storageTask, "storage", 4096, nullptr, 1, nullptr, 0);
}

void recover(const char *dir) {
  DIR *d = opendir(dir);
  if (!d) {
    return;
  }
  std::vector<std::string> tmps;
  while (dirent *e = readdir(d)) {
    std::string n = e->d_name;
    if (n.size() > 4 && n.compare(n.size() - 4, 4, ".tmp") == 0 && n != ".upload.tmp") {
      tmps.push_back(std::string(dir) + "/" + n);
    }
  }
  closedir(d);
  for (const std::string &tmp : tmps) {
    std::string target = tmp.substr(0, tmp.size() - 4);
    if (recoverTmp(exists(target)) == TmpRecovery::DeleteTmp) {
      remove(tmp.c_str());
      ESP_LOGW(TAG, "dropped %s", tmp.c_str());
    } else {
      rename(tmp.c_str(), target.c_str());
      ESP_LOGW(TAG, "recovered %s", target.c_str());
    }
  }
}

void writeAsync(const std::string &path, std::vector<uint8_t> data) {
  Job job{new std::string(path), new std::vector<uint8_t>(std::move(data))};
  pendingJobs++;
  if (xQueueSend(queue, &job, portMAX_DELAY) != pdTRUE) {
    delete job.path;
    delete job.data;
    pendingJobs--;
  }
}

bool writeNow(const std::string &path, const uint8_t *p, size_t n) {
  flush(); // an older queued version must not overwrite this one
  xSemaphoreTake(fsLock, portMAX_DELAY);
  bool ok = atomicReplace(path, p, n, true);
  xSemaphoreGive(fsLock);
  ESP_LOGI(TAG, "%s %s (%u bytes, now)", ok ? "wrote" : "FAILED", path.c_str(), (unsigned)n);
  return ok;
}

bool copyFile(const std::string &from, const std::string &to) {
  FILE *f = fopen(from.c_str(), "rb");
  if (!f) {
    return false;
  }
  std::vector<uint8_t> data;
  uint8_t buf[1024];
  size_t n;
  while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
    data.insert(data.end(), buf, buf + n);
  }
  fclose(f);
  return writeNow(to, data.data(), data.size());
}

bool replaceWith(const std::string &tmp, const std::string &path) {
  if (tmp != tmpPath(path)) {
    return false;
  }
  flush();
  xSemaphoreTake(fsLock, portMAX_DELAY);
  bool ok = atomicReplace(path, nullptr, 0, false);
  xSemaphoreGive(fsLock);
  return ok;
}

void flush() {
  while (pendingJobs.load() > 0) {
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

bool exists(const std::string &path) {
  struct stat st;
  return stat(path.c_str(), &st) == 0;
}

} // namespace Storage
