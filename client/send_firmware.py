import socket
import os
import struct
import time

MDNS_HOST = "esp32.local"
FALLBACK_IP = "172.16.101.116"
PORT = 1234
FW_FILE = "firmware/firmware.bin"

if not os.path.exists(FW_FILE):
    raise RuntimeError(f"Firmware file {FW_FILE} not found!")

# Resolve IP
try:
    esp32_ip = socket.gethostbyname(MDNS_HOST)
    print("[INFO] mDNS resolved:", esp32_ip)
except:
    print("[WARN] mDNS not available, using fallback IP")
    esp32_ip = FALLBACK_IP

# Connect
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
s.connect((esp32_ip, PORT))
print("[INFO] Connected to ESP32 at", esp32_ip)

# Send firmware size first (4 bytes)
fw_size = os.path.getsize(FW_FILE)
s.sendall(struct.pack("<I", fw_size))  # little-endian unsigned int
print(f"[INFO] Sent firmware size: {fw_size} bytes")

# Send firmware data
sent = 0
with open(FW_FILE, "rb") as f:
    while True:
        chunk = f.read(1024)
        if not chunk:
            break
        s.sendall(chunk)
        sent += len(chunk)
        print(f"[DEBUG] Sent {sent}/{fw_size} bytes")

print("[INFO] Transfer complete")

# Wait for ESP32 response
resp = s.recv(1024)
print("[ESP32]:", resp.decode(errors="ignore"))

s.close()

