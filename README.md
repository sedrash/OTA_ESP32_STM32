# OTA_ESP32_STM32

## Déploiement distribué de modèles de Machine Learning sur microcontrôleurs (ESP32 ↔ STM32) avec OTA

---

## Présentation du projet

Ce projet met en œuvre une architecture Edge AI distribuée permettant :

* Le déploiement de modèles de Machine Learning sur STM32
* La mise à jour à distance OTA (*Over-The-Air*) via ESP32
* La communication UART entre ESP32 et STM32
* L’envoi de tenseurs ML depuis un PC vers STM32
* Le stockage de firmware dans SPIFFS sur ESP32
* L’automatisation complète via scripts Shell

L’ESP32 agit comme une passerelle Wi-Fi entre un serveur distant et une carte STM32.

Projet réalisé dans le cadre d’un stage au laboratoire **M-Group (KU Leuven)**.

---

## Architecture générale

```mermaid
flowchart LR
    PC[PC / Serveur] -->|HTTP| ESP[ESP32 - Passerelle Wi-Fi]
    ESP -->|UART| STM[STM32 - Inférence TFLite Micro]
    PC -->|Python - Tenseur ML| STM
    ESP -->|SPIFFS| FS[(Firmware.bin)]
```

---

## Rôle des composants

### PC / Serveur

* Héberge les firmwares STM32
* Démarre un serveur HTTP
* Convertit les images en tenseurs ML
* Envoie les données via UART

---

### ESP32

* Connexion Wi-Fi
* Téléchargement du firmware par HTTP
* Stockage dans SPIFFS
* Transmission UART vers STM32
* Gestion OTA

---

### STM32

* Réception UART
* Exécution de modèles TensorFlow Lite Micro
* Inférence embarquée locale

---

## Structure du dépôt

```
OTA_ESP32_STM32/
│
├── client/
├── server_ESP32/
├── stm32/
├── spiffs_image/
├── ML_lite/
│   ├── image_detection_float32.py
│   ├── model_small_float16.tflite
│   └── model_small_float32.tflite
│
├── esp32_build_flash_monitor.sh
├── flash_spiffs.sh
├── http_server.sh
├── publish_latest_bin.sh
└── README.md
```

---

## Technologies utilisées

### Matériel

* ESP32
* STM32 (NUCLEO)

### Logiciels

* ESP-IDF
* STM32CubeIDE
* TensorFlow Lite Micro
* Python (OpenCV, NumPy, PySerial)
* Bash

### Protocoles

* UART
* HTTP
* SPIFFS

---

## Utilisation

### 1. Compiler et flasher l’ESP32

```bash
./esp32_build_flash_monitor.sh server_ESP32/
```

---

### 2. Lancer le serveur HTTP

```bash
./http_server.sh
```

---

### 3. Générer SPIFFS et flasher le firmware STM32

```bash
./flash_spiffs.sh
```

---

### 4. Envoyer un tenseur ML vers STM32

```bash
python3 ML_lite/image_detection_float32.py
```

Le script :

* charge une image
* redimensionne en 96×96
* normalise
* convertit en float16
* transmet via UART

---

## Protocole UART

Format :

```
STX (0x02) + DATA + ETX (0x03)
```

Le STM32 envoie `ready` lorsqu’il est prêt à recevoir.

---

## Machine Learning embarqué

Les modèles sont convertis en `.tflite` puis intégrés côté STM32 avec :

* TensorFlow Lite Micro
* Quantification float16 / float32
* Inférence locale

---

## Limitations

* OTA ESP32 → STM32 partiellement fonctionnel
* Flash STM32 depuis ESP32 non stabilisé
* Tests ML complexes non finalisés

---

## Objectif

Créer une plateforme expérimentale pour :

* Déploiement automatique de modèles ML
* OTA sur microcontrôleurs
* Validation Edge AI
* Simulation distribuée

Applications potentielles :

* IoT
* Industrie 4.0
* Edge AI
* Systèmes embarqués intelligents

---

## Auteur

Sedra Shalhawi
ESAIP – IR3
Stage M-Group – KU Leuven

---


