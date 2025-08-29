#!/bin/bash
# -----------------------------------------------------------------------------
# Simple HTTP server running on Fedora to serve firmware files.
# All files placed in ../firmware/ will be accessible from ESP32 via WiFi.
#
# Example:
#   - Put test.txt or firmware.bin in client/firmware/
#   - Run this script
#   - Access from browser or curl:
#       http://<Fedora-IP>/test.txt
# -----------------------------------------------------------------------------

# Go to the firmware directory relative to this script
cd "$(dirname "$0")/../firmware"

# Print info for the user
echo "HTTP server started "
echo "Serving files from: $(pwd)"
echo "Example access: http://<Fedora-IP>/test.txt"

# Launch Python HTTP server on port 808
python3 -m http.server 80
