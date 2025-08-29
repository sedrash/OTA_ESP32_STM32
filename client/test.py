import socket
import struct
import time

# --- Données à envoyer ---
nums = [1.5, 2.25]
data = struct.pack('<2f', *nums)
print(f"[DEBUG] Données packées (bytes): {data}")

# --- Configuration ---
MDNS_HOST = "esp32.local"       # via mDNS
FALLBACK_IP = "192.168.0.180"   # IP affichée par l’ESP32 au boot
PORT = 1234

# --- Résolution mDNS avec fallback ---
try:
    esp32_ip = socket.gethostbyname(MDNS_HOST)
    print("[INFO] Résolution mDNS OK:", esp32_ip)
except Exception as e:
    print("[WARN] Impossible de résoudre esp32.local, utilisation IP fixe...")
    esp32_ip = FALLBACK_IP

# --- Connexion ---
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
s.connect((esp32_ip, PORT))
print("[INFO] Connecté à", esp32_ip)

# petite pause pour laisser le temps au STM32 de reset
time.sleep(2)

# --- Envoi ---
print("[INFO] Envoi des données à la STM32...")
s.sendall(data)
print(f"[DEBUG] {len(data)} octets envoyés.")

# --- Réception ---
try:
    response = s.recv(1024)
    if response:
        print("[ESP32]:", response.decode(errors="ignore"))
except:
    print("[WARN] Pas de réponse reçue")

s.close()
