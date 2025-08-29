import time
import struct
from PIL import Image
import tensorflow as tf
import numpy as np
import serial
import cv2

# --- Parameters ---
IMG_W, IMG_H, IMG_C = 96, 96, 3  # RGB 96x96 image
PORT = '/dev/ttyACM0'
BAUD = 115200

# --- Communication Protocol Definitions ---
STX = b'\x02'  # Start of Text
ETX = b'\x03'  # End of Text
READY_SIGNAL = b'ready\r\n'  # The signal we expect from the STM32


def prepare_tensor_from_image(path):
    """
    Loads, preprocesses, and converts an image to a normalized
    and flattened float16 numpy array.
    """
    try:
        # Load the image using OpenCV
        image = cv2.imread(path)
        if image is None:
            raise FileNotFoundError(f"Image not found at path: {path}")

        # Preprocess the image to match the model's input shape
        input_image = cv2.resize(image, (IMG_W, IMG_H))
        input_image = cv2.cvtColor(input_image, cv2.COLOR_BGR2RGB)

        # Normalize the pixel values to the range [0, 1]
        input_image = input_image / 255.0

        # Flatten the image array and convert to float16
        tensor_data = input_image.flatten().astype(np.float16)

        print(f"[DEBUG] Tensor shape: {tensor_data.shape}, dtype: {tensor_data.dtype}")
        print(f"[DEBUG] Binary length = {len(tensor_data.tobytes())} bytes")
        return tensor_data

    except Exception as e:
        print(f"Error preparing image tensor: {e}")
        return None


def send_tensor(ser, tensor_data):
    """
    Sends the tensor data via UART using the custom protocol.
    Protocol: STX (1 byte) + DATA (n bytes) + ETX (1 byte)
    """
    print("[INFO] Sending tensor...")
    ser.write(STX)
    ser.write(tensor_data.tobytes())
    ser.write(ETX)
    print("[INFO] Tensor sent")


def receive_all(ser):
    """Reads all lines from the STM32 until no more data is available."""
    while True:
        line = ser.readline()
        if not line:
            break
        print("[STM32]", line.decode(errors="ignore").strip())


if __name__ == "__main__":
    image_path = "/home/sedra/Documents/PythonProject3/rose.jpg"

    tensor_to_send = prepare_tensor_from_image(image_path)

    if tensor_to_send is not None:
        try:
            # Set a shorter timeout for waiting for the ready signal
            with serial.Serial(PORT, BAUD, timeout=5) as ser:
                print("[INFO] Waiting for the STM32 board to be ready...")

                # Wait for the "ready" signal from the STM32 with a timeout
                ready = False
                start_time = time.time()
                while not ready and (time.time() - start_time < 5):  # 5 second timeout
                    line = ser.readline()
                    if line.strip() == b'ready':
                        ready = True
                        print("[INFO] STM32 board is ready!")

                if not ready:
                    print("[ERROR] Timeout waiting for STM32 ready signal. Check STM32 firmware and serial connection.")
                else:
                    # Now the board is ready, we can send the tensor
                    send_tensor(ser, tensor_to_send)

                    # Receive and print any response from the STM32 board
                    receive_all(ser)

        except serial.SerialException as e:
            print(f"Serial port error: {e}. Please check the port name and permissions.")
        except Exception as e:
            print(f"An unexpected error occurred: {e}")
