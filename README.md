# t-NES – NES emulator for the LilyGO T-Deck

[![License](https://img.shields.io/github/license/steitec/t-nes)](LICENSE)
[![Hardware](https://img.shields.io/badge/hardware-LilyGO%20T--Deck%20%2F%20Plus-blue)](https://lilygo.cc/products/t-deck)
[![ESP32-S3](https://img.shields.io/badge/chip-ESP32--S3-orange)](https://www.espressif.com/en/products/socs/esp32-s3)

**t-NES** brings NES games to the **LilyGO T-Deck** and **T-Deck Plus**. It is based on the nofrendo core from
[Esp32-S3-nes-emulator-by-DSN](https://github.com/derdacavga/Esp32-S3-nes-emulator-by-DSN) (itself derived from
[espressif/esp32-nesemu](https://github.com/espressif/esp32-nesemu)). The built-in keyboard is the gamepad, games are
`.nes` files on the SD card, and it runs as a slot of **[T-Boot](https://github.com/steitec/t-boot)** or standalone.

> **Status:** in design. Nothing to install yet.

### Planned

- NES picture 1:1 on the 320×240 display, sound through the built-in speaker
- Keyboard as gamepad with several keys held at once (needs the
  [T-Keyboard firmware](https://github.com/steitec/t-keyboard); a notice appears with older keyboard firmware)
- Default keys: W A S D = D-pad, K = B, L = A, Enter = Start, right Shift = Select; changeable in the settings
- Battery saves (e.g. Zelda) and 4 save states per game on the SD card
- Menu: save/load state, volume, key mapping, reset, power off, back to T-Boot

Design: [docs/superpowers/specs/2026-12-17-t-nes-design.md](docs/superpowers/specs/2026-12-17-t-nes-design.md)

## License

GPL-3.0, see [LICENSE](LICENSE). The nofrendo core keeps its original license notices.
