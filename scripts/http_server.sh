#!/bin/bash
# --------------------------------------------------------
# Start Fedora HTTP server to serve firmware files on port 80
# --------------------------------------------------------

FIRMWARE_DIR="$(pwd)/client/firmware"
PORT=80

echo "[INFO] Serving files from $FIRMWARE_DIR"
echo "[INFO] Access: http://<Fedora-IP>/<filename>"

cd $FIRMWARE_DIR || exit
sudo python3 -m http.server $PORT

