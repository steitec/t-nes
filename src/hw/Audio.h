// t-NES: I2S sound to the T-Deck's MAX98357A, 32 kHz mono 16 bit (GPL-3.0)
// writeFrame() blocks while the DMA buffers are full: this paces the emulation.
#pragma once
#include <cstddef>
#include <cstdint>

namespace Audio {
constexpr uint32_t SAMPLE_RATE = 32000;
void begin();
void setVolume(uint8_t v);                        // 0..10
void writeFrame(int16_t *samples, size_t n);      // scales by the volume in place
void silence();                                   // when the emulation pauses (menu)
} // namespace Audio
