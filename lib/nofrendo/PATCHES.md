# Changes to the nofrendo core in t-NES

Source: `src/` of [Esp32-S3-nes-emulator-by-DSN](https://github.com/derdacavga/Esp32-S3-nes-emulator-by-DSN)
(itself from [espressif/esp32-nesemu](https://github.com/espressif/esp32-nesemu), nofrendo by Matthew Conte).
Not taken from DSN: `osd.cpp`, `tft_driver.h`, `turning.h`, `mem_shim.c` (the t-NES platform layer is
`src/emu/osd_tdeck.cpp`).

1. **License legends restored.** DSN had removed the file headers. The nofrendo license says that every copy
   must carry them, so each file starts again with its header from espressif/esp32-nesemu. `map010.c` (not in
   espressif's tree) is marked as coming from DSN.
2. `nes.c` / `nes.h`: `nes_frame(bool draw)` runs exactly one frame. t-NES drives the frames itself; nofrendo's
   timer-based `nes_emulate()` / `main_loop()` are not used.
3. `nes_rom.c`: no battery RAM file I/O in `rom_load` / `rom_free` (`rom_loadsram` / `rom_savesram` removed). t-NES
   reads and writes `<name>.sav` itself, atomically and while the game runs.
4. `nesstate.c` / `nesstate.h`: `state_save_to(path)` / `state_load_from(path)`. `state_save()` / `state_load()`
   call them with the old slot path.
5. `gui.c`: `gui_sendmsg` only logs (`vsnprintf`, no overlay in the picture).

## nes.c: no APU frame IRQ

`nes_checkfiq()` no longer raises the frame IRQ. nofrendo does not model its acknowledge (reading `$4015`), so
the IRQ fired every frame. Super Mario Bros. 3's IRQ handler expects only the MMC3 IRQ, never returned to its
main loop and overflowed the stack (screen full of wrong tiles, no sound). Hardly any game relies on the
frame IRQ.
