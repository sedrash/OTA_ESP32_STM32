#!/bin/bash
# Script: esp32_build_flash_monitor.sh
# Build, flash, and monitor ESP32 project
# Usage: ./esp32_build_flash_monitor.sh <path_to_project>

if [ -z "$1" ]; then
  echo "Usage: $0 <path_to_project>"
  exit 1
fi

PROJECT_PATH=$1

echo "Activating ESP-IDF environment..."
source ~/.espressif/python_env/idf4.4_py3.10_env/bin/activate
source ~/esp-idf-v4.4.4/export.sh

echo "Building ESP32 project in $PROJECT_PATH..."
cd $PROJECT_PATH || exit
idf.py build

echo "Flashing ESP32..."
idf.py flash

echo "Starting monitor..."
idf.py monitor
