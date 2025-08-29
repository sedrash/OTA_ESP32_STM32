#!/bin/bash
# Script: env_activate.sh
# Activate ESP-IDF environment

echo "Activating ESP-IDF environment..."

source ~/.espressif/python_env/idf4.4_py3.10_env/bin/activate
source ~/esp-idf-v4.4.4/export.sh

echo "ESP-IDF environment ready"
