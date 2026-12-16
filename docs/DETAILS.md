# Technical details

## Pipeline

```mermaid
flowchart LR
    A["Probe set"] -->|Wi-Fi| B["Raspberry Pi 4"]
    B -->|USB| C["LoRa transmitter"]
    C -->|868 MHz radio| D["LoRa receiver"]
    D -->|Wi-Fi| E["ThingSpeak cloud"]
    E --> F["Dashboard"]
```

1. **Measure.** A Python service on the Raspberry Pi polls the probe set every 20 seconds over the local network and scales the raw values.
2. **Transmit.** The Pi writes one short text packet to the transmitter board, which sends it by LoRa and shows it on its screen.
3. **Publish.** The receiver checks that each field is numeric and uploads the packet to ThingSpeak. If an upload fails, it retries with the newest reading.
4. **View.** The dashboard reads the cloud channel and shows current values, trends, reference ranges and connection status, with CSV export.

| Transmitter | Receiver |
|---|---|
| ![Transmitter board screen showing packet 293 being sent](images/tx-node.jpg) | ![Receiver board screen showing signal strength and upload counters](images/rx-node.jpg) |
| Shows each packet as it is sent | Shows signal strength, packet count and upload results |

## Data format

Each reading is a single line of about 45 characters, with one letter per parameter:

```
T27.5,P7.41,D218,E436,S254,G0.996,O625,C4.36
```

| Code | Parameter | Unit | Scale from raw value |
|---|---|---|---|
| T | Temperature | °C | ÷ 10 |
| P | pH | pH | ÷ 100 |
| D | Total dissolved solids (TDS) | ppm | × 1 |
| E | Electrical conductivity (EC) | µS/cm | × 1 |
| S | Salinity | ppm | × 1 |
| G | Specific gravity | – | ÷ 1000 |
| O | Redox potential (ORP) | mV | × 1 |
| C | Conductivity factor (CF) | – | ÷ 100 |

LoRa settings: 868 MHz, spreading factor 7, bandwidth 125 kHz, coding rate 4/5, 14 dBm.

## Results

The channel holds 1,358 readings from four sessions between July and October 2026. Unless noted, the figures below come from the 21 October session on tap water.

- **Radio link:** no packet loss seen at bench distance, with signal strength between −18 and −28 dBm.
- **Data integrity:** for this instrument, EC should equal 2 × TDS, and CF should equal EC ÷ 100. I used these two relationships to check that no field was swapped or mis-scaled on the way to the cloud. Across all four sessions, EC matched exactly in 1,281 of the 1,358 readings. The rest are brief mismatches, consistent with the probe updating its values one at a time.
- **Measured values:** the last 47 readings, all taken after the ORP fix described below, stayed within these ranges:

| Temperature | pH | TDS | EC | ORP |
|---|---|---|---|---|
| 26.8–27.5 °C | 7.41–7.54 | 218–220 ppm | 436–440 µS/cm | 595–625 mV |

## Problems I solved

### Redox readings were ten times too low

I compared the instrument's own screen with the values reaching the cloud. pH matched at 7.38 and temperature was within 0.1 °C, but redox potential read **633 mV** on the instrument and **63.1 mV** in the cloud.

![Instrument screen showing pH 7.38, 27.8 °C and 633 mV](images/instrument.jpg)

The cause was a wrong scale factor of 0.1 in the Python script. After I corrected it, the cloud values moved to the expected range (625 mV in the next reading). ORP data recorded before the fix must be multiplied by 10.

![Cloud redox readings jumping from 63.1 to 625 mV after the fix, next to the instrument's 633 mV](images/orp-fix.png)

### The whole system depended on a cloud subscription

The script used to fetch the probe's encryption key from the manufacturer's cloud at every start. When the trial subscription expired, the system stopped, with no error shown at the sensing node.

The key only changes when the probe is paired again, so I moved it into local configuration and removed the cloud call. The system now reads the probe locally and needs no subscription.

### Misleading hardware faults

- **Random reboots and Wi-Fi drops** came from a phone charger that could not supply the Pi with enough current. A 5 V / 3 A supply fixed it.
- **A board that powered on but never appeared to the Pi** was connected with a charge-only USB cable.

## Current limitations

- **Uploads:** about half of the upload attempts fail over the phone hotspot used for testing (96 succeeded and 104 failed in one run).
- **Calibration:** the probes have not been calibrated with pH buffer solutions, so the readings are indicative only.
- **Range:** the LoRa link has only been tested at bench distance.
- **Stale readings:** if the probe disconnects while the service is running, the script keeps sending the last known values.
- **Probes out of water:** these readings are logged like any others, with values such as pH 15 or zero.

## Next steps

1. Replace the phone hotspot with a dedicated router and fixed addresses.
2. Calibrate the pH probe at 4.00, 6.86 and 9.18.
3. Detect and reject stale or out-of-water readings.
4. Measure the LoRa range outdoors.
5. Add a Wi-Fi setup page to the receiver, so changing networks does not need a re-flash.
