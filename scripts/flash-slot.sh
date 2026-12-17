#!/bin/sh
# Write the app into a T-Boot slot over USB: scripts/flash-slot.sh [1|2] [port]
set -e
SLOT=${1:-1}
PORT=${2:-$(ls /dev/ttyACM* 2>/dev/null | head -1)}
case "$SLOT" in
  1) ADDR=0x1A0000 ;;
  2) ADDR=0x6A0000 ;;
  *) echo "slot must be 1 or 2"; exit 1 ;;
esac
"$HOME/.platformio/penv/bin/pio" run -e tdeck
PY="$HOME/.platformio/penv/bin/python"
ESPTOOL="$HOME/.platformio/packages/tool-esptoolpy/esptool.py"
"$PY" "$ESPTOOL" --chip esp32s3 --port "$PORT" --baud 921600 --after watchdog-reset write-flash "$ADDR" .pio/build/tdeck/firmware.bin
