<div align="center">

<img src="images/project-banner.jpg" alt="8-Channel nRF24L01 RC System - transmitter and receiver" width="100%">

# 8-Channel nRF24L01 RC System

**A homemade 2.4 GHz, 8-channel radio-control transmitter and receiver built with two Arduino Nano boards and EBYTE 2.4 GHz PA+LNA radio modules (rated range up to 2.5 km).**

![Arduino Nano](https://img.shields.io/badge/Arduino-Nano-00979D?style=for-the-badge&logo=arduino&logoColor=white)
![nRF24L01](https://img.shields.io/badge/Radio-nRF24L01%20PA%2FLNA-1f6feb?style=for-the-badge)
![Channels](https://img.shields.io/badge/Channels-8-2ea043?style=for-the-badge)
![Range](https://img.shields.io/badge/Range-up%20to%202.5%20km-d29922?style=for-the-badge)
![RF](https://img.shields.io/badge/RF%20channel-108%20%7C%201%20Mbps-6e7681?style=for-the-badge)
![License](https://img.shields.io/badge/License-MIT-lightgrey?style=for-the-badge)

</div>

---

## Table of Contents

1. [Overview](#overview)
2. [Important hardware notes](#important-hardware-notes)
3. [Photos](#photos)
4. [Features](#features)
5. [Hardware components](#hardware-components)
6. [The 8 channels](#the-8-channels)
7. [Transmitter pin connections](#transmitter-pin-connections)
8. [Receiver output pin connections](#receiver-output-pin-connections)
9. [nRF24L01 wiring](#nrf24l01-wiring)
10. [RF communication settings](#rf-communication-settings)
11. [EEPROM trim functionality](#eeprom-trim-functionality)
12. [Failsafe](#failsafe)
13. [Serial Monitor debugging](#serial-monitor-debugging)
14. [Installation and Arduino IDE setup](#installation-and-arduino-ide-setup)
15. [Uploading the TX and RX code](#uploading-the-tx-and-rx-code)
16. [Testing procedure](#testing-procedure)
17. [Working principle](#working-principle)
18. [Notes and limitations](#notes-and-limitations)
19. [Future improvements](#future-improvements)
20. [Repository structure](#repository-structure)
21. [Credits and license](#credits-and-license)

---

## Overview

This project is a FlySky-style radio-control system built from scratch on perfboard. A transmitter reads two joysticks, two analog knobs, two switches and six trim buttons, and sends the result as an 8-byte packet about 100 times per second over a 2.4 GHz link built on the EBYTE PA+LNA radio module. The receiver turns every channel into a standard **1000–2000 µs** servo/ESC pulse and falls back to a safe state when the link is lost.

It can drive RC servos and ESCs for planes, drones, cars or any other project that accepts standard RC pulses.

> **Safety:** always remove propellers and secure motors when testing. Use at your own risk.

## Important hardware notes

> [!IMPORTANT]
> **Fit BOTH capacitors on the radio module's power pins (VCC and GND), as close to the module as possible, on the transmitter AND on the receiver:**
>
> 1. **one electrolytic capacitor** (typically 10 µF or larger; observe polarity), and
> 2. **one 104 ceramic capacitor** (104 = 100 nF).
>
> Without them the nRF module can run unstable: `NRF: NOT CONNECTED` messages, dropped packets, a failed start-up or a much shorter range.
>
> **Keep every wire between the radio module and the Arduino Nano as short as possible.** Long jumper wires on the SPI lines (CE, CSN, SCK, MOSI, MISO) and on the 3.3 V supply cause the same kind of problems.

### Radio module used

This project uses exactly one radio module type, on both the transmitter and the receiver:

**EBYTE 2.4GHz Receiver PA+LNA DIP 20dBm Wireless Serial Port Module SMA-K Antenna Interface** (model **E01C-ML01DP5**, as printed on the modules in the photos)

| Property | Value |
|---|---|
| Frequency | 2.4 GHz band (2.400–2.525 GHz, 125 channels) |
| Transmit power | 20 dBm (100 mW) max, PA + LNA |
| Interface | SPI, 2.54 mm DIP pins |
| Antenna | SMA-K connector (external 2.4 GHz antenna) |
| Supply | 2.0–3.6 V (this project uses **3.3 V**) |
| **Rated range** | **up to 2.5 km** in ideal open line-of-sight conditions (manufacturer rating) |

> The 2.5 km figure is the manufacturer's rating under ideal conditions. Real range depends on the antenna, line of sight, supply quality, data rate (this project runs at 1 Mbps) and local interference.

## Photos

### Transmitter

<p align="center">
  <img src="images/transmitter.jpg" alt="Transmitter: Arduino Nano, two joysticks, two knobs, two toggle switches, six trim buttons and nRF24L01 PA/LNA module" width="85%">
</p>

### Receiver

<p align="center">
  <img src="images/receiver.jpg" alt="Receiver: Arduino Nano with nRF24L01 PA/LNA module and servo header" width="40%">
</p>

### Hardware test setup

<p align="center">
  <img src="images/hardware-setup.jpg" alt="Receiver driving six servos and a brushless motor through an ESC" width="85%">
</p>

### Receiver back side

<p align="center">
  <img src="images/receiver-backside.jpg" alt="Hand-wired back side of the receiver perfboard" width="45%">
</p>

## Features

- 8 channels: 4 stick channels, 2 analog auxiliary channels and 2 on/off auxiliary channels
- EBYTE PA+LNA 2.4 GHz radio modules with SMA antennas on both sides, rated for **up to 2.5 km** range
- RF channel 108, 1 Mbps, PA level HIGH, auto-ACK enabled
- Transmission about every 10 ms (up to ~100 packets/s)
- Three-axis **trim** (roll, pitch, yaw) with six buttons, saved in **EEPROM**
- Servo-standard outputs: **1000–2000 µs**
- **Failsafe** after 1 second without packets
- `DEBUG` switch for Serial Monitor diagnostics on both sides (link status, packets per second, NRF chip check)
- Identical packet structure and radio settings on both sketches

## Hardware components

### Transmitter

| Qty | Component | Notes |
|---|---|---|
| 1 | Arduino Nano | ATmega328P |
| 1 | EBYTE 2.4GHz Receiver PA+LNA DIP 20dBm Wireless Serial Port Module SMA-K Antenna Interface | E01C-ML01DP5, 20 dBm, SPI, rated range up to 2.5 km |
| 1 | 2.4 GHz SMA antenna | Fitted to the module's SMA-K connector |
| 2 | Joysticks (gimbals) | 4 analog axes on A0–A3 |
| 2 | Potentiometer knobs | Analog AUX channels on A4, A5 |
| 2 | Toggle switches | Digital AUX channels on D7, D8 |
| 6 | Tactile push buttons | Trim buttons on D1–D6 |
| 1 | **Electrolytic capacitor (required)** | Across the radio module's VCC and GND, as close to the module as possible |
| 1 | **104 ceramic capacitor, 100 nF (required)** | Across the radio module's VCC and GND, right at the module pins |
| 1 | Perfboard and 3D-printed frame | |
| – | Buzzer, LED with resistor | Fitted on the board but **not driven by the current sketch** |

### Receiver

| Qty | Component | Notes |
|---|---|---|
| 1 | Arduino Nano | ATmega328P |
| 1 | EBYTE 2.4GHz Receiver PA+LNA DIP 20dBm Wireless Serial Port Module SMA-K Antenna Interface | E01C-ML01DP5, same module as the transmitter |
| 1 | 2.4 GHz SMA antenna | Fitted to the module's SMA-K connector |
| 1 | **Electrolytic capacitor (required)** | Across the radio module's VCC and GND, as close to the module as possible |
| 1 | **104 ceramic capacitor, 100 nF (required)** | Across the radio module's VCC and GND, right at the module pins |
| 1 | Perfboard | Hand-wired |
| – | Servos, ESC and brushless motor | As used in the test photo (a "SimonK 30A" ESC is visible) |
| – | 5 V supply for servos (ESC BEC or regulator) | Do not power servos from the Nano's 5 V pin |

### Software

| Item | Version / source |
|---|---|
| Arduino IDE | 1.8.x or 2.x |
| **RF24** library by TMRh20 | Install from the Library Manager |
| `SPI`, `EEPROM`, `Servo` | Included with the Arduino IDE |

## The 8 channels

| Channel | Function | TX source | Range sent | RX output |
|---|---|---|---|---|
| CH1 | Roll | A3 (+ trim 1) | 0–255 | 1000–2000 µs |
| CH2 | Pitch | A2 (+ trim 2) | 0–255 | 1000–2000 µs |
| CH3 | Throttle | A1 | 0–255 | 1000–2000 µs |
| CH4 | Yaw | A0 (+ trim 3) | 0–255 | 1000–2000 µs |
| CH5 | AUX1 (analog) | A4 | 0–255 | 1000–2000 µs |
| CH6 | AUX2 (analog) | A5 | 0–255 | 1000–2000 µs |
| CH7 | AUX3 (switch) | D7 | 0 / 1 | 1000 µs / 2000 µs |
| CH8 | AUX4 (switch) | D8 | 0 / 1 | 1000 µs / 2000 µs |

Roll, pitch, yaw and both analog AUX channels are reversed in the transmitter (`Border_Map(..., true)`). Throttle is not.

## Transmitter pin connections

| Arduino Nano pin | Function |
|---|---|
| A0 | Yaw stick |
| A1 | Throttle stick |
| A2 | Pitch stick |
| A3 | Roll stick |
| A4 | AUX1 knob |
| A5 | AUX2 knob |
| D1 | Trim button 1 (roll +) – disabled when `DEBUG 1` |
| D2 | Trim button 2 (roll −) |
| D3 | Trim button 3 (pitch +) |
| D4 | Trim button 4 (pitch −) |
| D5 | Trim button 5 (yaw +) |
| D6 | Trim button 6 (yaw −) |
| D7 | AUX3 switch (`INPUT_PULLUP`) |
| D8 | AUX4 switch (`INPUT_PULLUP`) |
| D9 | nRF24L01 CE |
| D10 | nRF24L01 CSN |
| D11 / D12 / D13 | nRF24L01 MOSI / MISO / SCK |

Buttons and switches connect between the pin and GND. See [docs/transmitter-wiring.md](docs/transmitter-wiring.md).

## Receiver output pin connections

| Channel | Function | Arduino Nano pin |
|---|---|---|
| CH1 | Roll | **A0** if `DEBUG 1`, **D0** if `DEBUG 0` |
| CH2 | Pitch | D2 |
| CH3 | Throttle | D3 |
| CH4 | Yaw | D4 |
| CH5 | AUX1 | D5 |
| CH6 | AUX2 | D6 |
| CH7 | AUX3 | D7 |
| CH8 | AUX4 | D8 |
| – | nRF24L01 CE / CSN | D9 / D10 |
| – | nRF24L01 MOSI / MISO / SCK | D11 / D12 / D13 |

See [docs/receiver-wiring.md](docs/receiver-wiring.md).

## nRF24L01 wiring

The wiring is the same on the transmitter and the receiver. **Keep these wires as short as possible.**

| nRF24L01 module | Arduino Nano |
|---|---|
| VCC | 3.3 V |
| GND | GND |
| CE | D9 |
| CSN | D10 |
| SCK | D13 |
| MOSI | D11 |
| MISO | D12 |
| IRQ | not connected |

> **Warning:** the module runs on **3.3 V**, never 5 V.

> [!IMPORTANT]
> **Fit BOTH capacitors on the radio module's power pins (VCC and GND), as close to the module as possible, on the transmitter AND on the receiver:**
>
> 1. **one electrolytic capacitor** (typically 10 µF or larger; observe polarity), and
> 2. **one 104 ceramic capacitor** (104 = 100 nF).
>
> Without them the nRF module can run unstable: `NRF: NOT CONNECTED` messages, dropped packets, a failed start-up or a much shorter range.
>
> **Keep every wire between the radio module and the Arduino Nano as short as possible.** Long jumper wires on the SPI lines (CE, CSN, SCK, MOSI, MISO) and on the 3.3 V supply cause the same kind of problems.


## RF communication settings

These must be **identical** in both sketches.

| Setting | Value |
|---|---|
| RF channel (`RF_CH`) | 108 (2508 MHz) |
| Data rate (`RF_RATE`) | `RF24_1MBPS` |
| PA level (`RF_PA`) | `RF24_PA_HIGH` |
| Auto-ACK (`USE_ACK`) | 1 (enabled) |
| Retries | `setRetries(5, 15)` |
| Pipe address | `"00001"` |
| Payload size | `sizeof(Signal)` = 8 bytes |
| Transmit interval | ≥ 10 ms |

## EEPROM trim functionality

Three trims (roll, pitch, yaw) are controlled by six buttons. Each trim moves the stick-centre point used by `Border_Map()`.

| Trim | Button + | Button − | EEPROM address |
|---|---|---|---|
| Roll | D1 | D2 | 1 |
| Pitch | D3 | D4 | 3 |
| Yaw | D5 | D6 | 5 |

- Default centre: **512** (used when the EEPROM is empty or holds an out-of-range value)
- Step: **15** ADC counts per press, with a 130 ms delay
- Allowed range: **280–630**
- Stored as `value / 4` (one byte), restored as `byte × 4` at power-up

> With `DEBUG 1`, trim button 1 on D1 is disabled because D1 is the Serial TX pin. Roll trim can then only be decreased (D2).

## Failsafe

If the receiver gets **no packet for more than 1 second**, it resets all channels to a safe state:

| Channel | Failsafe pulse |
|---|---|
| Throttle (CH3) | 1000 µs (value 0) |
| Roll, Pitch, Yaw (CH1, CH2, CH4) | ≈ 1498 µs (value 127, centred) |
| AUX1, AUX2 (CH5, CH6) | 1000 µs (value 0) |
| AUX3, AUX4 (CH7, CH8) | 1000 µs (value 0) |

The receiver starts in this same state at power-up. Normal control resumes automatically with the next packet.

## Serial Monitor debugging

Set `#define DEBUG 1` in a sketch, upload it, and open the Serial Monitor at **115200 baud**. Some status messages printed by the sketches are written in Hinglish; their meaning is listed in the table below.

| | `DEBUG 1` | `DEBUG 0` |
|---|---|---|
| Serial output | On, 115200 baud | Off |
| **TX** trim button 1 (D1) | Disabled | Enabled |
| **RX** CH1 output pin | A0 | D0 |

Output format, taken from the sketches (values are illustrative):

```text
=== 8CH TX ===
NRF: CONNECTED, OK
CH1 ROLL:127 CH2 PITCH:127 CH3 THR:0 CH4 YAW:127 CH5:127 CH6:127 CH7:1 CH8:1
LINK: ACK OK=198  FAIL=0
```

```text
=== 8CH RX ===
NRF: CONNECTED, OK
SIGNAL: RECEIVING 99 pkt/s | total:1234 | age:3ms || CH1:127 CH2:127 CH3:0 CH4:127 CH5:127 CH6:127 CH7:1 CH8:1
```

| Message | Meaning |
|---|---|
| `NRF: CONNECTED, OK` | Chip found, channel and data rate correct |
| `NRF: NOT CONNECTED` | Check wiring, 3.3 V supply and the capacitor |
| `NRF: chip mila par settings galat` | Chip found, but channel or data rate is wrong (usually a power problem) |
| `LINK: ACK OK / FAIL` | TX: acknowledged vs. failed transmissions in the last 2 s |
| `SIGNAL: NOT RECEIVED YET` | RX: no packet since power-up |
| `SIGNAL: RECEIVING n pkt/s` | RX: link is active |
| `SIGNAL: LOST (failsafe)` | RX: no packet for > 1 s, failsafe active |

## Installation and Arduino IDE setup

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Open **Sketch → Include Library → Manage Libraries…** and install **RF24** by *TMRh20*.
3. Select **Tools → Board → Arduino Nano** and **Tools → Processor → ATmega328P**. If uploading fails, try **ATmega328P (Old Bootloader)**, which many Nano clones need.
4. Clone the repository:

```bash
git clone https://github.com/workbyank/8-Channel-nRF24L01-RC-System.git
```

## Uploading the TX and RX code

| Step | Transmitter | Receiver |
|---|---|---|
| 1 | Open `Transmitter/Transmitter.ino` | Open `Receiver/Receiver.ino` |
| 2 | Connect the TX Nano by USB | Connect the RX Nano by USB |
| 3 | Select the correct **Port** | Select the correct **Port** |
| 4 | Check `RF_CH`, `RF_RATE`, `RF_PA`, `USE_ACK` and the address | Same values as the transmitter |
| 5 | Choose `DEBUG 1` (testing) or `DEBUG 0` (normal use) | Choose `DEBUG 1` or `DEBUG 0` |
| 6 | Click **Upload** | Disconnect the CH1 signal wire if `DEBUG 0` (D0), then **Upload** |

## Testing procedure

> Remove propellers and secure motors before any test.

1. **Receiver alone.** Upload the receiver with `DEBUG 1`, open the Serial Monitor at 115200 baud. Expect `NRF: CONNECTED, OK` and `SIGNAL: NOT RECEIVED YET`.
2. **Transmitter alone.** Upload the transmitter with `DEBUG 1`. Expect `NRF: CONNECTED, OK`. `FAIL` counts will be high while the receiver is off.
3. **Link.** Power both. The receiver should show `SIGNAL: RECEIVING` with a packet rate close to 100 pkt/s, and the transmitter `LINK: ACK OK` with `FAIL=0` or very low.
4. **Sticks.** Move each stick and knob and confirm that the matching channel value changes from 0 to 255 (roll, pitch, yaw and AUX centred at 127; throttle at 0 when idle).
5. **Switches.** Toggle D7 and D8 and confirm CH7 / CH8 flip between 0 and 1.
6. **Servos.** Connect servos to the receiver outputs (with a proper 5 V supply and common GND) and confirm smooth 1000–2000 µs movement.
7. **Trims.** Press the trim buttons and confirm the matching centre moves. Power-cycle the transmitter to confirm the trims are restored.
8. **Failsafe.** Switch the transmitter off. After about 1 second the receiver must print `SIGNAL: LOST (failsafe)`, throttle must go to 1000 µs and the sticks to centre.
9. **Final configuration.** Set `DEBUG 0` on both sketches and upload again for normal use.

## Working principle

```mermaid
flowchart LR
  A["Sticks, knobs, switches<br/>and trim buttons"] --> B["Arduino Nano (TX)<br/>read, trim, map to 0-255"]
  B --> C["nRF24L01 PA/LNA<br/>CH 108, 1 Mbps"]
  C -. "2.4 GHz, 8-byte packet" .-> D["nRF24L01 PA/LNA<br/>(RX)"]
  D -. "auto-ACK" .-> C
  D --> E["Arduino Nano (RX)<br/>Servo library + failsafe"]
  E --> F["8 outputs<br/>1000-2000 us"]
```

1. The transmitter reads six analog inputs and two switches and maps them to bytes (0–255, or 0/1 for switches).
2. The bytes are packed into an 8-byte `Signal` struct and sent every ≥ 10 ms.
3. The receiver reads the packet, converts each byte to a pulse of 1000–2000 µs and outputs it with the `Servo` library.
4. If packets stop for more than 1 s, the receiver applies the failsafe values.

Full details: [docs/working-principle.md](docs/working-principle.md).

## Notes and limitations

- **Switch polarity:** AUX3/AUX4 use `INPUT_PULLUP`; a switch closed to GND sends 0 (1000 µs), an open switch sends 1 (2000 µs).
- **Trim presses pause transmission** for 130 ms per step, so the packet rate drops while a trim button is held.
- **Throttle calibration** (570 / 800 / 1023) is hard-coded for the joystick used in this build.
- **RF channel 108 = 2508 MHz.** Many regions limit licence-exempt use to 2483.5 MHz (channel 83). Check your local regulations.
- **Power:** the PA+LNA module needs a stable 3.3 V supply with the electrolytic and 104 ceramic capacitors fitted at its pins; servos need their own 5 V supply.
- **Wiring length:** keep the wires between the radio module and the Nano as short as possible.
- **Range:** the module is rated for up to 2.5 km in ideal open line-of-sight conditions; real range will be lower, especially at 1 Mbps and with obstacles or interference.
- The buzzer and LED on the transmitter are not used by the current sketch.
- No telemetry: the link is one-way (the ACK carries no data).

## Future improvements

- Use the buzzer and LED for link, low-battery and trim-centre feedback
- ACK-payload telemetry (battery voltage, RSSI-style link quality) back to the transmitter
- OLED status screen on the transmitter
- Non-blocking trim handling and `EEPROM.update()`
- Channel reversing, dual rates and expo
- Stick calibration routine stored in EEPROM
- Model memory (several saved profiles)
- Configurable failsafe values and RF channel
- Frequency hopping for better interference resistance
- PPM or SBUS output for flight controllers
- Dedicated 3.3 V regulator for the PA+LNA radio module
- 3D-printed enclosure and custom PCB

## Repository structure

```text
8-Channel-nRF24L01-RC-System/
├── README.md
├── LICENSE
├── .gitignore
├── Transmitter/
│   └── Transmitter.ino
├── Receiver/
│   └── Receiver.ino
├── images/
│   ├── project-banner.jpg
│   ├── transmitter.jpg
│   ├── receiver.jpg
│   ├── hardware-setup.jpg
│   └── receiver-backside.jpg
└── docs/
    ├── transmitter-wiring.md
    ├── receiver-wiring.md
    └── working-principle.md
```

## Credits and license

**Designed and Developed by Ankit.**

- LinkedIn: [linkedin.com/in/ankit-kumar-31b757236](https://www.linkedin.com/in/ankit-kumar-31b757236)

Built with the [RF24 library](https://github.com/nRF24/RF24) by TMRh20 and the Arduino `Servo`, `SPI` and `EEPROM` libraries.

Released under the [MIT License](LICENSE).
