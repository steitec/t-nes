// t-NES: ST7789 320x240 (GPL-3.0); init sequence from t-64 (Waveshare demo, adjusted for the T-Deck)
#include "Display.h"
#include "../board/TDeckBoard.h"
#include <Arduino.h>
#include <atomic>
#include <esp_private/gdma.h>
#include <freertos/semphr.h>
#include <hal/dma_types.h>
#include <hal/spi_ll.h>

SPIClass LCDspi(FSPI);

static constexpr int PIN_SCK = 40, PIN_MISO = 38, PIN_MOSI = 41, CS = 12, DC = 11;
// The ST7789 is specified up to about 62 MHz. 80 MHz (the next step of the SPI clock) is
// needed for 60 frames/s and works on many panels, but is not guaranteed: so it is a setting,
// and only for the game picture. Commands, menus and texts always use 40 MHz and stay readable.
static const SPISettings SETTINGS(40000000, MSBFIRST, SPI_MODE0);
static const SPISettings SETTINGS_FAST(80000000, MSBFIRST, SPI_MODE0);
static std::atomic<bool> fastMode{false};

static void cmd(uint8_t c) {
  digitalWrite(DC, LOW);
  LCDspi.write(c);
  digitalWrite(DC, HIGH);
}

static void command(uint8_t c, const uint8_t *data = nullptr, size_t n = 0) {
  LCDspi.beginTransaction(SETTINGS);
  digitalWrite(CS, LOW);
  cmd(c);
  if (n) {
    LCDspi.writeBytes(data, n);
  }
  digitalWrite(CS, HIGH);
  LCDspi.endTransaction();
}

// inside a transaction with CS low
static void window(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
  uint16_t x1 = x + w - 1, y1 = y + h - 1;
  uint8_t cx[4] = {(uint8_t)(x >> 8), (uint8_t)x, (uint8_t)(x1 >> 8), (uint8_t)x1};
  uint8_t cy[4] = {(uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(y1 >> 8), (uint8_t)y1};
  cmd(0x2A);
  LCDspi.writeBytes(cx, 4);
  cmd(0x2B);
  LCDspi.writeBytes(cy, 4);
  cmd(0x2C);
}

// --- DMA ---
// Arduino's SPI driver sends 64 bytes at a time and waits for each; the gaps cost about
// 5 ms per NES frame. Its register setup stays (the SD card uses the same bus through it);
// only the pixel data goes through a GDMA channel of our own.
static constexpr size_t DESC_BYTES = 4092; // longest word-aligned part per descriptor (12 bit length)
static constexpr int DESCS = 8;
static constexpr size_t DMA_MAX = 32 * 1024; // the SPI counts up to 2^18 bits per transfer
static DMA_ATTR dma_descriptor_align4_t descs[DESCS];
static gdma_channel_handle_t dma = nullptr;
static SemaphoreHandle_t dmaDone = nullptr;
static bool sending = false;
static uint32_t savedUser = 0;

static bool onDmaEof(gdma_channel_handle_t, gdma_event_data_t *, void *) {
  BaseType_t woken = pdFALSE;
  xSemaphoreGiveFromISR(dmaDone, &woken);
  return woken == pdTRUE;
}

static void dmaBegin() {
  dmaDone = xSemaphoreCreateBinary();
  gdma_channel_alloc_config_t alloc = {};
  alloc.direction = GDMA_CHANNEL_DIRECTION_TX;
  gdma_channel_handle_t ch = nullptr;
  if (!dmaDone || gdma_new_ahb_channel(&alloc, &ch) != ESP_OK) {
    log_e("display: no DMA channel, sending without DMA");
    return;
  }
  gdma_transfer_config_t transfer = {};
  transfer.max_data_burst_size = 16;
  gdma_tx_event_callbacks_t cbs = {};
  cbs.on_trans_eof = onDmaEof;
  if (gdma_connect(ch, GDMA_MAKE_TRIGGER(GDMA_TRIG_PERIPH_SPI, 2)) != ESP_OK ||
      gdma_config_transfer(ch, &transfer) != ESP_OK ||
      gdma_register_tx_event_callbacks(ch, &cbs, nullptr) != ESP_OK) {
    log_e("display: DMA setup failed, sending without DMA");
    gdma_disconnect(ch);
    gdma_del_channel(ch);
    return;
  }
  dma = ch;
}

// inside a transaction with CS low, after window()
static void dmaStart(const uint8_t *data, size_t len) {
  size_t left = len;
  for (int i = 0; left; i++) {
    size_t n = left > DESC_BYTES ? DESC_BYTES : left;
    descs[i].dw0.size = n;
    descs[i].dw0.length = n;
    descs[i].dw0.suc_eof = n == left;
    descs[i].dw0.owner = DMA_DESCRIPTOR_BUFFER_OWNER_DMA;
    descs[i].buffer = (void *)data;
    descs[i].next = n == left ? nullptr : &descs[i + 1];
    data += n;
    left -= n;
  }
  spi_dev_t *hw = &GPSPI2;
  savedUser = hw->user.val;
  hw->user.usr_miso = 0; // send only
  spi_ll_set_mosi_bitlen(hw, len * 8);
  xSemaphoreTake(dmaDone, 0);
  gdma_reset(dma);
  spi_ll_dma_tx_fifo_reset(hw);
  spi_ll_outfifo_empty_clr(hw);
  spi_ll_dma_tx_enable(hw, true);
  gdma_start(dma, (intptr_t)&descs[0]);
  spi_ll_apply_config(hw);
  spi_ll_user_start(hw);
}

static void dmaFinish() {
  // the DMA is done a moment before the SPI has sent its last bytes
  bool ok = xSemaphoreTake(dmaDone, pdMS_TO_TICKS(100)) == pdTRUE;
  spi_dev_t *hw = &GPSPI2;
  uint32_t t0 = micros();
  while (spi_ll_get_running_cmd(hw)) {
    if (micros() - t0 > 1000) {
      ok = false;
      break;
    }
  }
  gdma_stop(dma);
  spi_ll_dma_tx_enable(hw, false);
  spi_ll_cpu_tx_fifo_reset(hw);
  hw->user.val = savedUser;
  if (!ok) {
    log_e("display: DMA transfer did not finish");
  }
}

namespace Display {

void begin() {
  pinMode(CS, OUTPUT);
  digitalWrite(CS, HIGH);
  pinMode(DC, OUTPUT);
  LCDspi.begin(PIN_SCK, PIN_MISO, PIN_MOSI);
  dmaBegin();
  command(0x01); // software reset (no reset line on the T-Deck)
  delay(150);
  command(0x11); // sleep out
  delay(120);
  static const uint8_t madctl = 0x60; // MX | MV: landscape, as in T-Boot (and t-64)
  command(0x36, &madctl, 1);
  static const uint8_t colmod = 0x05; // 16 bit
  command(0x3A, &colmod, 1);
  static const uint8_t b0[] = {0x00, 0xE8};
  command(0xB0, b0, sizeof(b0));
  static const uint8_t b2[] = {0x0C, 0x0C, 0x00, 0x33, 0x33};
  command(0xB2, b2, sizeof(b2));
  static const uint8_t b7 = 0x75, bb = 0x1A, c0 = 0x2C, c3 = 0x13, c4 = 0x20, c6 = 0x0F;
  command(0xB7, &b7, 1);
  command(0xBB, &bb, 1);
  command(0xC0, &c0, 1);
  static const uint8_t c2[] = {0x01, 0xFF};
  command(0xC2, c2, sizeof(c2));
  command(0xC3, &c3, 1);
  command(0xC4, &c4, 1);
  command(0xC6, &c6, 1);
  static const uint8_t d0[] = {0xA4, 0xA1};
  command(0xD0, d0, sizeof(d0));
  static const uint8_t d6 = 0xA1;
  command(0xD6, &d6, 1);
  static const uint8_t e0[] = {0xD0, 0x0D, 0x14, 0x0D, 0x0D, 0x09, 0x38,
                               0x44, 0x4E, 0x3A, 0x17, 0x18, 0x2F, 0x30};
  command(0xE0, e0, sizeof(e0));
  static const uint8_t e1[] = {0xD0, 0x09, 0x0F, 0x08, 0x07, 0x14, 0x37,
                               0x44, 0x4D, 0x38, 0x15, 0x16, 0x2C, 0x2E};
  command(0xE1, e1, sizeof(e1));
  command(0x21); // inversion on
  fill(0, 0, WIDTH, HEIGHT, 0);
  command(0x29); // display on
  TDeckBoard::backlight(true);
}

void fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
  static uint16_t line[WIDTH];
  uint16_t c = panelColor(color);
  for (int i = 0; i < w; i++) {
    line[i] = c;
  }
  LCDspi.beginTransaction(SETTINGS);
  digitalWrite(CS, LOW);
  window(x, y, w, h);
  for (int r = 0; r < h; r++) {
    LCDspi.writeBytes((const uint8_t *)line, w * 2);
  }
  digitalWrite(CS, HIGH);
  LCDspi.endTransaction();
}

void push(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *px) {
  LCDspi.beginTransaction(SETTINGS);
  digitalWrite(CS, LOW);
  window(x, y, w, h);
  LCDspi.writeBytes((const uint8_t *)px, (size_t)w * h * 2);
  digitalWrite(CS, HIGH);
  LCDspi.endTransaction();
}

void pushAsync(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *px) {
  size_t len = (size_t)w * h * 2;
  pushWait();
  if (!dma || len > DMA_MAX) {
    push(x, y, w, h, px);
    return;
  }
  LCDspi.beginTransaction(fastMode.load() ? SETTINGS_FAST : SETTINGS);
  digitalWrite(CS, LOW);
  window(x, y, w, h);
  dmaStart((const uint8_t *)px, len);
  sending = true;
}

void setFast(bool fast) { fastMode.store(fast); }

void pushWait() {
  if (!sending) {
    return;
  }
  dmaFinish();
  sending = false;
  digitalWrite(CS, HIGH);
  LCDspi.endTransaction();
}

void sleep(bool asleep) {
  if (asleep) {
    TDeckBoard::backlight(false);
    command(0x10);
  } else {
    command(0x11);
    delay(120);
    TDeckBoard::backlight(true);
  }
}

} // namespace Display
