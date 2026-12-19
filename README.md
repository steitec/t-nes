# t-NES – NES emulator for the LilyGO T-Deck

[![Release](https://img.shields.io/github/v/release/steitec/t-nes?sort=semver)](https://github.com/steitec/t-nes/releases/latest)
[![License](https://img.shields.io/github/license/steitec/t-nes)](LICENSE)
[![Hardware](https://img.shields.io/badge/hardware-LilyGO%20T--Deck%20%2F%20Plus-blue)](https://lilygo.cc/products/t-deck)
[![ESP32-S3](https://img.shields.io/badge/chip-ESP32--S3-orange)](https://www.espressif.com/en/products/socs/esp32-s3)
[![T-Boot catalog](https://img.shields.io/badge/T--Boot-in%20catalog-teal)](https://github.com/steitec/t-boot-catalog)
[![Wiki](https://img.shields.io/badge/docs-wiki-informational)](https://github.com/steitec/t-nes/wiki)

**t-NES** brings NES games to the **LilyGO T-Deck** and **T-Deck Plus**. It is based on the nofrendo core from
[Esp32-S3-nes-emulator-by-DSN](https://github.com/derdacavga/Esp32-S3-nes-emulator-by-DSN) (itself derived from
[espressif/esp32-nesemu](https://github.com/espressif/esp32-nesemu)). The built-in keyboard is the gamepad, games are
`.nes` files on the SD card, the sound comes out of the built-in speaker, and it runs as a slot of
**[T-Boot](https://github.com/steitec/t-boot)**, a launcher for the T-Deck, or standalone.

> [!IMPORTANT]
> **Keyboard firmware required.** To use the keyboard as a gamepad (keys held, several keys at once), the T-Deck's
> keyboard controller needs the **[T-Keyboard firmware](https://github.com/steitec/t-keyboard)**. The stock LilyGO
> firmware only reports key presses, so games are not really playable with it. t-NES checks the firmware at start
> and shows a notice if it is old or missing. How to flash it: see the
> [T-Keyboard README](https://github.com/steitec/t-keyboard#readme).

**Documentation: [Wiki](https://github.com/steitec/t-nes/wiki)** · Details: [docs/TDECK.md](docs/TDECK.md) · [Changelog](CHANGELOG.md)

### Quick install with T-Boot

1. Install T-Boot from the browser: **[T-Boot web flasher](https://steitec.github.io/t-boot/)** (Chrome, Edge or Firefox 151+, T-Deck over USB).
2. Start T-Boot and connect to WiFi. Open the **Catalog**: t-NES is listed under **Tools** as *t-NES (NES Emulator)*.
   Install it into a free slot.
3. Copy your `.nes` games into the folder `/nes/` on the SD card (FAT32), then start t-NES from T-Boot.
   Without a card reader, games can be copied over USB while t-NES runs (see [docs/TDECK.md](docs/TDECK.md)).

Without WiFi, download `t-nes-vX.Y.Z-app.bin` from the [latest release](https://github.com/steitec/t-nes/releases/latest),
copy it to the SD card and install it in T-Boot (**SD** → file → slot).

Without T-Boot: the **[t-NES web flasher](https://steitec.github.io/t-nes/)** installs t-NES standalone. This replaces
T-Boot and the firmwares in its slots, so installing with T-Boot is recommended.

Remember the [T-Keyboard firmware](https://github.com/steitec/t-keyboard) on the keyboard controller (see above).

### Controls

| NES        | T-Deck (default)                  |
|------------|-----------------------------------|
| D-pad      | W A S D                           |
| B          | K                                 |
| A          | L                                 |
| Start      | Enter                             |
| Select     | right Shift                       |
| Menu       | trackball click, or Alt + Backspace |

The keys can be changed in *Settings → Key mapping* or in the game menu. In the menus: trackball or
W/S + Enter, Backspace = back.

### 30 or 60 frames per second

By default the display shows about 30 of the 60 frames per second; game speed and sound are always full speed.
*Settings → Display → fast* shows all 60. It drives the display faster than its specification (80 MHz), which not
every T-Deck may manage: with wrong colours, pixel errors or shifted lines in games, set it back to *safe*. The
menus are always drawn at the safe speed.

### What works

- NES picture 1:1 (256×240) in the middle of the 320×240 display, sound through the speaker, volume 0–10
- Keyboard as gamepad: several keys held at once (T-Keyboard firmware)
- Game list of `/nes/` on the SD card, with settings (key mapping, volume, display speed; standalone also sleep time and keyboard light)
- Battery saves (e.g. Zelda) as `<game>.sav` next to the game, written a few seconds after the game changes them
- 4 save states per game with date and time (`<game>.ss0` … `.ss3`). Loading a state first backs up the battery save
  as `<game>.sav.bak`.
- The time comes from T-Boot, or briefly over T-Boot's WiFi (NTP) when T-Boot has not set it
- Game menu: continue, save/load state, volume, key mapping, reset, game list, power off, back to T-Boot
- Sleep after inactivity (T-Boot's setting under T-Boot), wake with a trackball click
- Mappers 0–5, 7–11, 15, 16, 18, 19, 24, 32–34, 40–42, 46, 50, 64–66, 70, 73, 75, 78, 79, 85, 87, 93, 94, 99, 160,
  229, 231 (tested: 1 Zelda, 2 DuckTales, 3 Donkey Kong Classics, 4 Super Mario Bros. 3 and Tetris (Tengen))

### What does not work (yet)

- No PAL timing: every game runs at 60 Hz.
- Not every game works with nofrendo; some mappers are incomplete.
- No ROMs are included. Use your own dumps.

### License and origin

t-NES is GPL-3.0 (see [LICENSE](LICENSE)). The nofrendo core in `lib/nofrendo/` is © Matthew Conte and others,
LGPL-2.0, with changes by Espressif, DSN and for t-NES (see [licenses/nofrendo.txt](licenses/nofrendo.txt) and
[lib/nofrendo/PATCHES.md](lib/nofrendo/PATCHES.md)). The 8×8 font is from
[dhepper/font8x8](https://github.com/dhepper/font8x8) (public domain).
