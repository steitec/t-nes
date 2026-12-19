# Changelog

Changes of t-NES, the NES emulator for the LilyGO T-Deck. Releases are git tags `vMAJOR.MINOR.PATCH` with an app
image for a [T-Boot](https://github.com/steitec/t-boot) slot; the build takes the version from `git describe`.

## Unreleased

- USB screenshots of a running game show one frozen frame; before, moving figures could be torn or missing.

## 0.2.0 – 2026-12-19

- 60 frames per second: new setting *Display: fast* (80 MHz). The default stays *safe* (40 MHz, about 30 frames per
  second), because 80 MHz is above the display's specification; menus always use the safe speed.
- The game picture is sent by DMA: steady 30 instead of 25 frames per second with the default setting.
- Measurement build `tdeck-perf`: logs frame rates and times.

## 0.1.1 – 2026-12-17

- USB screenshot: `scripts/nes_upload.py shot screen.png` saves what the display shows as a PNG.
- `nes_upload.py` reads whole lines (much faster).
- Remote control over USB: `nes_upload.py key enter`, `key d+l 800`, `nav down|click` drive t-NES like the
  keyboard and trackball (scripted tests, documentation screenshots).
- All screens in English.
- Fix: Super Mario Bros. 3 crawled (title curtain did not rise) when no USB host read the serial log: the core
  logged every VRAM read. The core log is off now, and logging never waits for a USB host.
- Fix: a key still held when the menu closes no longer reaches the game (Enter on "Continue" paused SMB3).
- Fix: the game list updates after a USB upload.
- Fix: dashes showed as "?" on the screens.
- Game list: a gap after *Settings*, which is shown in cyan.

## 0.1.0 – 2026-12-17

- First version: nofrendo core (from Esp32-S3-nes-emulator-by-DSN), NES picture 1:1 on the T-Deck display,
  sound through the speaker.
- Keyboard as gamepad with the [T-Keyboard firmware](https://github.com/steitec/t-keyboard) (several keys at once);
  notice at start with older keyboard firmware.
- Key mapping in the settings (default W A S D, K = B, L = A, Enter = Start, right Shift = Select); menu with a
  trackball click or Alt + Backspace.
- Game list of `/nes/` on the SD card; copying games over USB (`scripts/nes_upload.py`).
- Battery saves (`.sav`), 4 save states per game with date and time; loading a state backs up the `.sav` as `.sav.bak`.
- Time from T-Boot or briefly via T-Boot's WiFi (NTP).
- Sleep after inactivity, power off, back to T-Boot.
