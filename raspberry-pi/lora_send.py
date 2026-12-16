import tinytuya, serial, time
from datetime import datetime

# Device credentials live in config.py (copy config.example.py), never in this file.
from config import DEVICE_ID, DEVICE_IP, LOCAL_KEY

SERIAL_PORT = "/dev/ttyUSB0"
BAUD_RATE   = 115200
INTERVAL    = 20

# Tuya data point -> (packet prefix, scale)
FACTORS = {
    "8":   ("T",  0.1),
    "106": ("P",  0.01),
    "111": ("D",  1),
    "116": ("E",  1),
    "121": ("S",  1),
    "126": ("G",  0.001),
    "131": ("O",  1),
    "136": ("C",  0.01),
}

ORDER = ["T", "P", "D", "E", "S", "G", "O", "C"]
cache = {}


def connect_sensor():
    if not LOCAL_KEY:
        raise RuntimeError("LOCAL_KEY is empty in config.py")
    dev = tinytuya.Device(
        dev_id=DEVICE_ID, address=DEVICE_IP,
        local_key=LOCAL_KEY, version=3.5
    )
    dev.set_socketPersistent(True)
    dev.set_socketTimeout(15)
    return dev


def update(data):
    if not data or "dps" not in data:
        return False
    for dp, raw in data["dps"].items():
        if dp in FACTORS:
            name, scale = FACTORS[dp]
            cache[name] = round(raw * scale, 3)
    return True


def build_packet():
    parts = []
    for k in ORDER:
        if k in cache:
            parts.append(f"{k}{cache[k]}")
    return ",".join(parts)


if __name__ == "__main__":
    print("Starting LoRa sender...")

    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
    time.sleep(2)
    print(f"Serial open: {SERIAL_PORT}")

    d = connect_sensor()
    print("Sensor connected")

    while True:
        ok = update(d.status())
        print("\n" + datetime.now().strftime("%H:%M:%S"))

        if cache:
            packet = build_packet()
            print(f"  Data: {packet}")
            ser.write((packet + "\n").encode())
            ser.flush()
            print("  -> sent to LoRa")
        else:
            print("  Waiting for sensor data...")

        time.sleep(INTERVAL)
