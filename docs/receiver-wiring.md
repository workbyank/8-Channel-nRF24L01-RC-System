# Receiver Wiring

> All pin numbers below are taken from `Receiver/Receiver.ino`. Verify your own board with a multimeter before connecting servos or an ESC.

![Receiver](../images/receiver.jpg)

## 1. Radio module → Arduino Nano

Module: **EBYTE 2.4GHz Receiver PA+LNA DIP 20dBm Wireless Serial Port Module SMA-K Antenna Interface** (E01C-ML01DP5), identical to the transmitter.

| Module signal | Arduino Nano pin |
|---|---|
| VCC | **3.3 V** (never 5 V) |
| GND | GND |
| CE | **D9** |
| CSN | **D10** |
| SCK | D13 |
| MOSI | D11 |
| MISO | D12 |
| IRQ | not connected |

## 2. Output channels

Each output uses the Arduino `Servo` library and sends a pulse of **1000–2000 µs**.

| Channel | Function | Nano pin | Pulse generation |
|---|---|---|---|
| CH1 | Roll | **A0** (`DEBUG 1`) or **D0** (`DEBUG 0`) | `map(data.roll, 0, 255, 1000, 2000)` |
| CH2 | Pitch | D2 | `map(data.pitch, 0, 255, 1000, 2000)` |
| CH3 | Throttle | D3 | `map(data.throttle, 0, 255, 1000, 2000)` |
| CH4 | Yaw | D4 | `map(data.yaw, 0, 255, 1000, 2000)` |
| CH5 | AUX1 (analog) | D5 | `map(data.aux1, 0, 255, 1000, 2000)` |
| CH6 | AUX2 (analog) | D6 | `map(data.aux2, 0, 255, 1000, 2000)` |
| CH7 | AUX3 (switch) | D7 | `data.aux3 ? 2000 : 1000` |
| CH8 | AUX4 (switch) | D8 | `data.aux4 ? 2000 : 1000` |

### CH1 and the DEBUG flag

| `DEBUG` | CH1 pin | Why |
|---|---|---|
| 1 | A0 | D0 is the hardware Serial RX pin |
| 0 | D0 | Serial is not started |

With `DEBUG 0`, D0 is shared with the USB-serial chip. **Unplug the CH1 servo/ESC signal wire while uploading** a sketch.

## 3. Servo / ESC connector

| Servo wire | Connect to |
|---|---|
| Signal (usually orange/yellow/white) | Nano output pin from the table above |
| V+ (usually red) | A suitable 5 V supply (for example an ESC BEC or a separate regulator) |
| GND (usually brown/black) | Common ground, tied to the Nano GND |

Fit the electrolytic and the 104 ceramic capacitor across the radio module's VCC and GND, and keep the module wires as short as possible (see the power note in the transmitter wiring document).

Do **not** power several servos from the Nano's own 5 V pin; servo stall current can brown out the Nano and the radio.
The ground of the servo supply, ESC and Nano must be common.

## 4. Test hardware shown in the photographs

![Hardware setup](../images/hardware-setup.jpg)

The test photograph shows the receiver driving six servos plus a brushless motor through an ESC (label "SimonK 30A" visible), with an XT60 battery lead. The sketch does not say which channel is connected to the ESC; throttle is CH3 on D3 by design.

> **Safety:** remove propellers and secure the motor before any power-up test.

## 5. Back side of the receiver board

![Receiver back side](../images/receiver-backside.jpg)

Hand-soldered point-to-point wiring on perfboard. Pin labels written on the board edge in marker are partly legible in the photograph.
