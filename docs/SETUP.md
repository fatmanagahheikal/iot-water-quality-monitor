# Setup

## What you need

- pH-W218 8-in-1 water quality tester (Tuya-based, Wi-Fi)
- Raspberry Pi 4 with a 5 V / 3 A supply
- Two Heltec WiFi LoRa 32 V3 boards (863–928 MHz) **with antennas fitted**; never transmit without one
- A USB cable that carries data, between the Pi and the transmitter
- A 2.4 GHz Wi-Fi network that lets devices reach each other
- A ThingSpeak channel with eight fields, in the order of the [data format table](DETAILS.md#data-format)

## 1. Raspberry Pi

Copy the files in `raspberry-pi/` to `/home/admin/iot` on the Pi. If you use another user or folder, change the paths in `lora.service`.

```bash
cd /home/admin/iot
python3 -m venv venv
venv/bin/pip install -r requirements.txt
cp config.example.py config.py
```

Fill in `config.py`:

- **Device ID and local key:** run `venv/bin/python -m tinytuya wizard` once. It needs a Tuya developer account. The key stays valid until the probe is paired again.
- **Probe address:** run `venv/bin/python -m tinytuya scan`.

Install the service:

```bash
sudo cp lora.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now lora.service
journalctl -u lora.service -f
```

The probe accepts one local connection at a time. Stop the service before running any other script that talks to it.

## 2. LoRa boards

| Arduino IDE setting | Value |
|---|---|
| Boards URL | `https://resource.heltec.cn/download/package_heltec_esp32_index.json` |
| Board package | Heltec ESP32 Series Dev-boards 3.3.8 |
| Library | Heltec ESP32 Dev-Boards 2.1.6 |
| Board | Heltec WiFi LoRa 32(V3) |
| LoRaWAN region | EU868 |
| Serial speed | 115200 |

1. Upload `arduino/tx_lora_sender` to the transmitter and connect it to the Pi by USB.
2. In `arduino/rx_lora_thingspeak`, copy `secrets.example.h` to `secrets.h`, then add your Wi-Fi details and ThingSpeak write key.
3. Upload `arduino/rx_lora_thingspeak` to the receiver.

Both boards must use a frequency that is legal in your region.

## 3. Dashboard

In `dashboard/`, copy `config.example.js` to `config.js` and add your channel ID and read key. Then open `water_monitor.html` in a browser.

Anyone who can open a hosted copy of the dashboard can also see the read key.

## Troubleshooting

| Symptom | Likely cause | What to do |
|---|---|---|
| Transmitter stays on `waiting data...` | The Pi service is not sending | `sudo systemctl status lora.service` |
| `/dev/ttyUSB0` does not exist | Charge-only USB cable | Use a data cable, connected directly |
| Log shows `Waiting for sensor data...` | The probe's address changed | Run `tinytuya scan`, update `config.py`, restart the service |
| Receiver shows `WiFi:--` | Network is off or 5 GHz only | Use a 2.4 GHz network |
| Receiver shows `HTTP:-1` | No working internet connection | Check the network's internet access |
| pH near 15, or zeros | Probe heads are out of the water | Submerge all the probe heads |
| Pi reboots or drops Wi-Fi | Weak power supply | `vcgencmd get_throttled` should return `0x0` |
| `Failed to connect to ESP32-S3` on upload | Board is not in boot mode | Hold BOOT, tap RST, release BOOT, then upload |
