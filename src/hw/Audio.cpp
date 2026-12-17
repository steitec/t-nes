// t-NES: I2S sound (GPL-3.0); configuration as in t-64 (i2s_std, auto_clear)
#include "Audio.h"
#include <freertos/FreeRTOS.h>
#include <driver/i2s_std.h>
#include <cstring>

static i2s_chan_handle_t tx = nullptr;
static int volume = 6;

namespace Audio {

void begin() {
  i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  chan.auto_clear = true; // silence instead of a looping buffer when nothing is written
  chan.dma_desc_num = 4;
  chan.dma_frame_num = 256; // 4 x 256 samples = 32 ms
  i2s_new_channel(&chan, &tx, nullptr);
  i2s_std_config_t cfg = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(SAMPLE_RATE),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
      .gpio_cfg = {.mclk = I2S_GPIO_UNUSED,
                   .bclk = GPIO_NUM_7,
                   .ws = GPIO_NUM_5,
                   .dout = GPIO_NUM_6,
                   .din = I2S_GPIO_UNUSED,
                   .invert_flags = {.mclk_inv = false, .bclk_inv = false, .ws_inv = false}},
  };
  i2s_channel_init_std_mode(tx, &cfg);
  i2s_channel_enable(tx);
}

void setVolume(uint8_t v) { volume = v > 10 ? 10 : v; }

void writeFrame(int16_t *s, size_t n) {
  if (!tx) {
    return;
  }
  // volume curve: quadratic, 10 = full scale
  int32_t gain = volume * volume; // 0..100
  for (size_t i = 0; i < n; i++) {
    s[i] = (int16_t)((int32_t)s[i] * gain / 100);
  }
  size_t written = 0;
  i2s_channel_write(tx, s, n * sizeof(int16_t), &written, portMAX_DELAY);
}

void silence() {
  if (!tx) {
    return;
  }
  static int16_t zero[256] = {};
  size_t written = 0;
  for (int i = 0; i < 4; i++) {
    i2s_channel_write(tx, zero, sizeof(zero), &written, 20);
  }
}

} // namespace Audio
