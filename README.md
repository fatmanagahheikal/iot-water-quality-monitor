# IoT Water Quality Monitor

Eight water quality readings, sent by LoRa radio to the cloud and shown on a web dashboard. Once powered, it runs without a computer.

![The full system on a lab bench, labelled: probes in a water tank, tester, Raspberry Pi 4, LoRa transmitter, LoRa receiver and live dashboard](docs/images/system.jpg)

*The full system running on 21 October 2026, with live readings on the screen.*

**Built with:** Python · Arduino C++ (ESP32-S3) · LoRa 868 MHz · Raspberry Pi · ThingSpeak · JavaScript

| 8 | 20 s | 1,358 | 0 |
|:---:|:---:|:---:|:---:|
| parameters measured | between readings | readings stored in the cloud | LoRa packets lost in bench tests |

## One reading, end to end

![Four stages with pH 7.38 at each one: instrument screen, transmitter board, receiver board and dashboard](docs/images/journey.jpg)

## Up close

| Probes in the water | Raspberry Pi and transmitter | Receiver with its antenna |
|:---:|:---:|:---:|
| ![pH, temperature and other probes submerged in a glass tank](docs/images/probes-in-water.jpg) | ![Raspberry Pi 4 connected by USB to the LoRa transmitter board](docs/images/pi-and-transmitter.jpg) | ![LoRa receiver board and antenna, its screen showing signal strength and readings](docs/images/receiver-antenna.jpg) |

## Dashboard

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/images/dashboard-dark.png">
  <img src="docs/images/dashboard.png" alt="Dashboard with eight parameter tiles and a temperature chart">
</picture>

Current values, trends, reference ranges and CSV export. The hardware was off when I took this screenshot, so it reads "Offline". The photo at the top shows it live.

## A bug I caught by checking the instrument

![Cloud redox readings jumping from 63.1 to 625 mV after the fix, next to the instrument's 633 mV](docs/images/orp-fix.png)

The instrument showed 633 mV while the cloud stored 63.1. I traced it to a wrong scale factor in the Python script and corrected it. [More problems I solved](docs/DETAILS.md#problems-i-solved)

## Still to do

- Calibrate the probes; until then, readings are indicative only.
- Replace the phone hotspot, which drops about half of the uploads.
- Measure the LoRa range outdoors.

## Read more

- [Technical details](docs/DETAILS.md): data format, results, problems solved and limitations
- [Setup guide](docs/SETUP.md): hardware, installation and troubleshooting
- Code: [Raspberry Pi](raspberry-pi) · [transmitter](arduino/tx_lora_sender) · [receiver](arduino/rx_lora_thingspeak) · [dashboard](dashboard)

## Author

**Fatma Heikal**, researcher on the project. I did all the technical work: connecting the hardware, the Raspberry Pi service, the firmware for both LoRa boards, the cloud pipeline, the dashboard, and the testing and fault-finding.

**LinkedIn:** [Fatma Heikal](https://www.linkedin.com/in/fatma-heikal-029b90203)

**Contact:** [fatmaheikal777@gmail.com](mailto:fatmaheikal777@gmail.com)
