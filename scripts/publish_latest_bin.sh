#!/bin/bash
# --------------------------------------------------------
# Publish latest ESP32 firmware to Fedora client/firmware/
# --------------------------------------------------------

BIN_DIR=$(find server_ESP32 -type d -name "build")
DEST_DIR=client/firmware

LATEST_BIN=$(find $BIN_DIR -name "*.bin" -print0 | xargs -0 ls -t | head -n 1)

if [ -z "$LATEST_BIN" ]; then
  echo "[ERROR] No .bin file found in build directories."
  exit 1
fi

mkdir -p $DEST_DIR
cp "$LATEST_BIN" $DEST_DIR/

echo "[OK] Published: $(basename $LATEST_BIN) → $DEST_DIR"
