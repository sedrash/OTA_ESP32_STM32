#!/bin/bash
# Script pour copier firmware STM32 dans SPIFFS et flasher l'ESP32

# -------------------------------
# Configuration
# -------------------------------
STM32_BIN=~/Documents/STM32/test/Debug/test.bin   # chemin du .bin STM32
SPIFFS_DIR=./spiffs_image                        # répertoire pour SPIFFS
SPIFFS_BIN=./build/spiffs.bin                    # image SPIFFS générée
MOUNT_ADDR=0x120000                              # adresse SPIFFS dans partitions.csv
PORT=/dev/ttyUSB0                                # port série ESP32
IDF_PY=~/esp-idf-v4.4.4/tools/idf.py             # chemin vers idf.py
PYTHON=~/.espressif/python_env/idf4.4_py3.10_env/bin/python

# -------------------------------
# Étape 1 : Copier le firmware STM32
# -------------------------------
echo "[1] Copie du firmware STM32..."
mkdir -p $SPIFFS_DIR
cp $STM32_BIN $SPIFFS_DIR/firmware.bin || { echo " Erreur: test.bin introuvable"; exit 1; }

# -------------------------------
# Étape 2 : Générer spiffs.bin
# -------------------------------
echo "[2] Génération de l'image SPIFFS..."
$PYTHON $IDF_PATH/components/spiffs/spiffsgen.py 0x80000 $SPIFFS_DIR $SPIFFS_BIN || { echo " Erreur spiffsgen"; exit 1; }

# -------------------------------
# Étape 3 : Flasher SPIFFS à $MOUNT_ADDR
# -------------------------------
echo "[3] Flash SPIFFS sur l'ESP32..."
$IDF_PY -p $PORT -b 460800 write_flash $MOUNT_ADDR $SPIFFS_BIN || { echo " Erreur flash"; exit 1; }

# -------------------------------
# Étape 4 : Lancer monitor
# -------------------------------
echo "[4] Lancement du monitor..."
$IDF_PY -p $PORT -b 115200 monitor
