# t-NES – NES emulator on the LilyGO T-Deck

NES emulator (nofrendo core) for the LilyGO T-Deck / T-Deck Plus: picture on the built-in display, keyboard as
gamepad, games as `.nes` from the SD card, sound through the built-in speaker. Runs as a
[T-Boot](https://github.com/steitec/t-boot) slot or standalone.

## Build

```bash
pio run -e tdeck        # firmware: .pio/build/tdeck/firmware.bin
pio test -e native      # host tests of the logic (src/logic/)
```

Needs PlatformIO; the `tdeck` environment fetches pioarduino (Arduino core 3.3.x / ESP-IDF 5.5). The version
comes from `git describe` (`scripts/app_desc.py`).

## Install

**Under T-Boot** (recommended): copy `firmware.bin` to the SD card and install it in T-Boot (SD → file → slot),
or write it directly into a slot over USB:

```bash
scripts/flash-slot.sh 2            # builds, then writes slot 2 (0x6A0000); "1" = slot 1 (0x1A0000)
# or by hand:
esptool.py --chip esp32s3 write_flash 0x6A0000 .pio/build/tdeck/firmware.bin
```

After writing, the T-Deck restarts into T-Boot; start the slot from there.

**Standalone** (replaces T-Boot and its slots!): [web flasher](https://steitec.github.io/t-nes/)
(`web/`, published by `scripts/publish_web_flasher.sh`), or `pio run -e tdeck -t upload` writes bootloader, partition
table (`partitions_standalone.csv`) and the app.

## Keyboard

The keyboard is read in the event mode of the [T-Keyboard firmware](https://github.com/steitec/t-keyboard)
(press and release of every key, several keys at once). t-NES asks the controller for its version (`0x08`) at
start. With the stock firmware it shows a notice and falls back to the raw mode (newer LilyGO firmware) or to
characters (each key counts as held for 50 ms); games are not really playable that way.

Menu: trackball click or Alt + Backspace (always, whatever the key mapping). Building with `-DTNES_FORCE_OLD_KB`
pretends an old keyboard firmware (to see the notice).

## Games and files on the SD card

| File                         | What                                                        |
|------------------------------|-------------------------------------------------------------|
| `/nes/<game>.nes`            | the game (iNES)                                             |
| `/nes/<game>.sav`            | battery save, written 3 s after the game changes it, and when the menu opens |
| `/nes/<game>.sav.bak`        | the battery save from before the last *load state*          |
| `/nes/<game>.ss0` … `.ss3`   | save states; the date shown is the file time               |

Files are replaced via `<file>.tmp` (write, sync, remove the old file, rename); a `.tmp` left by a power cut is
finished or dropped at the next start.

Copy games over USB while t-NES runs (no card reader needed):

```bash
~/.platformio/penv/bin/python scripts/nes_upload.py put game.nes other.nes
~/.platformio/penv/bin/python scripts/nes_upload.py ls
~/.platformio/penv/bin/python scripts/nes_upload.py rm game.nes
~/.platformio/penv/bin/python scripts/nes_upload.py shot screen.png   # screenshot of the display (PNG)
~/.platformio/penv/bin/python scripts/nes_upload.py key enter          # remote control: press keys (names or 0-34)
~/.platformio/penv/bin/python scripts/nes_upload.py nav click          # remote control: trackball step or click
```

## Settings

Stored in NVS: under T-Boot in the slot's own namespace (T-Boot's *clear data* resets them), standalone in `tnes`.
Key mapping, volume and display speed always; sleep time and keyboard light only standalone (under T-Boot, T-Boot's settings apply).

*Display* is *safe* (40 MHz SPI, about 30 frames/s shown) by default; *fast* sends the game picture at 80 MHz (60
frames/s). The ST7789 is specified up to about 62 MHz, so *fast* may show picture errors on some devices. Menus
always use 40 MHz. `pio run -e tdeck-perf` builds a version that logs frame rates and times every 5 s.

## Time

Under T-Boot the clock set by T-Boot survives the restart into the slot. If it is not set and T-Boot's WiFi is on,
t-NES tries NTP (`pool.ntp.org`, time zone CET/CEST) for up to 10 s in the background; starting a game ends the
attempt and switches the WiFi off. Without a time the save slots show *used* instead of a date.

## Pins (T-Deck)

| What              | Pins                                           |
|-------------------|------------------------------------------------|
| Power on          | GPIO 10                                        |
| SPI (display, SD) | SCK 40, MISO 38, MOSI 41; display CS 12, DC 11, backlight 42; SD CS 39; LoRa CS 9 (kept high) |
| I2C (keyboard)    | SDA 18, SCL 8, address 0x55                    |
| Trackball         | up 3, down 15, left 1, right 2, click 0        |
| I2S (speaker)     | BCLK 7, WS 5, DOUT 6                           |
| Battery           | ADC GPIO 4 (×2)                                |

## Source overview

| Path                    | What                                                      |
|-------------------------|-----------------------------------------------------------|
| `src/App.cpp`           | flow: notice → game list → game → menu, sleep, power off  |
| `src/ui/`               | text screens (40×30, 8×8 font), menus, key mapping         |
| `src/emu/`              | nofrendo glue (`osd_tdeck.cpp`), frame loop, video, saves |
| `src/hw/`               | display, keyboard, trackball, sound, SD, storage, clock, USB upload |
| `src/logic/`            | hardware-free logic with host tests in `test/`            |
| `lib/nofrendo/`         | the NES core (see `PATCHES.md`)                           |
| `lib/TBootApi/`         | T-Boot slot API                                           |

Video: the core renders 8-bit palette indices into one of two 256×240 buffers; a task on core 0 converts the
finished buffer and sends it by DMA in 16-line blocks (one is sent while the next is converted). If it is still busy, the frame is skipped. The emulation runs on
core 1 and is paced by the I2S sound buffer (32 kHz, 533 samples per frame).
