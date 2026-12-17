// t-NES: copy games to /nes/ on the SD card over the USB serial port (GPL-3.0)
// Protocol: src/logic/UploadCmd.h; host tool: scripts/nes_upload.py
#pragma once

namespace UsbUpload {
void begin(); // after SdCard::begin(); task on core 0
unsigned generation(); // counts finished uploads and removals (the game list rebuilds when it changes)
}
