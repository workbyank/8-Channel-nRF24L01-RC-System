# Transmitter Wiring

> All pin numbers below are taken from `Transmitter/Transmitter.ino`. The photographs cannot prove every
> solder joint, so verify your own board with a multimeter before powering it.

![Transmitter](../images/transmitter.jpg)

## 1. Radio module → Arduino Nano

Module: **EBYTE 2.4GHz Receiver PA+LNA DIP 20dBm Wireless Serial Port Module SMA-K Antenna Interface** (E01C-ML01DP5).

CE and CSN are chosen in the sketch (`RF24 radio(9, 10);`). SCK, MOSI and MISO are the fixed hardware SPI pins of the ATmega328P.

| Module signal | Arduino Nano pin | Source |
|---|---|---|
| VCC | **3.3 V** (never 5 V) | Module requirement |
| GND | GND | – |
| CE | **D9** | Sketch |
| CSN | **D10** | Sketch |
| SCK | D13 | Hardware SPI |
| MOSI | D11 | Hardware SPI |
| MISO | D12 | Hardware SPI |
| IRQ | not connected | Not used by the sketch |

**Power note:** the PA+LNA module draws much more current during transmission than a basic nRF24L01. Use a stable 3.3 V source and fit **both** an **electrolytic capacitor** and a **104 ceramic capacitor (100 nF)** across the module's VCC and GND, as close to the module as possible. **Keep every wire between the module and the Nano as short as possible.** The sketch's own error message points to *wiring / 3.3V / capacitor* as the first things to check.

## 2. Analog inputs

| Nano pin | Variable in code | Output channel | Mapping in code |
|---|---|---|---|
| A3 | `rRoll` | CH1 Roll | `Border_Map(rRoll, 0, tvalue1, 1023, true)` |
| A2 | `rPit` | CH2 Pitch | `Border_Map(rPit, 0, tvalue2, 1023, true)` |
| A1 | `rThr` | CH3 Throttle | `Border_Map(rThr, 570, 800, 1023, false)` |
| A0 | `rYaw` | CH4 Yaw | `Border_Map(rYaw, 0, tvalue3, 1023, true)` |
| A4 | `rA1` | CH5 AUX1 | `Border_Map(rA1, 0, 512, 1023, true)` |
| A5 | `rA2` | CH6 AUX2 | `Border_Map(rA2, 0, 512, 1023, true)` |

Standard wiring for each potentiometer-type axis: one end to 5 V, the other end to GND, wiper to the analog pin.
Which physical stick axis feeds A0–A3 depends on how your gimbals are oriented; use the DEBUG serial output to confirm.

## 3. Digital inputs (all `INPUT_PULLUP`, active LOW)

Wire one side of each button/switch to the Nano pin and the other side to GND.

| Nano pin | Function | Notes |
|---|---|---|
| D1 | Trim button 1 – roll trim **+** | Shares the Serial TX pin. **Disabled when `DEBUG 1`** |
| D2 | Trim button 2 – roll trim **−** | |
| D3 | Trim button 3 – pitch trim **+** | |
| D4 | Trim button 4 – pitch trim **−** | |
| D5 | Trim button 5 – yaw trim **+** | |
| D6 | Trim button 6 – yaw trim **−** | |
| D7 | AUX3 switch | `data.aux3 = digitalRead(7)` |
| D8 | AUX4 switch | `data.aux4 = digitalRead(8)` |

### Switch polarity

With `INPUT_PULLUP`, an **open** switch reads `1` and a switch **closed to GND** reads `0`. The receiver turns `1` into 2000 µs and `0` into 1000 µs:

| Switch state | Value sent | RX output |
|---|---|---|
| Open (not connected to GND) | 1 | 2000 µs |
| Closed to GND | 0 | 1000 µs |

## 4. Trim EEPROM locations

| Trim | Buttons (+ / −) | Controls | EEPROM address |
|---|---|---|---|
| `tvalue1` | D1 / D2 | Roll centre | 1 |
| `tvalue2` | D3 / D4 | Pitch centre | 3 |
| `tvalue3` | D5 / D6 | Yaw centre | 5 |

## 5. Pins not used by the sketch

D0 (unused on the TX), A6 and A7. The buzzer, status LED and the 4-pin header visible on the board are **not driven by the current sketch**.

## 6. DEBUG mode pin conflict

`DEBUG 1` starts `Serial` at 115200 baud, which occupies D0/D1. Because trim button 1 is on D1, **its "+" function is compiled out** while debugging. Set `DEBUG 0` for normal use.
