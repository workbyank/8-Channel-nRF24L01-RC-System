# Working Principle

This document explains how the two sketches work together. Everything here is derived from `Transmitter/Transmitter.ino` and `Receiver/Receiver.ino`.

## 1. System overview

```mermaid
flowchart LR
  A["Sticks, knobs, switches<br/>and trim buttons"] --> B["Arduino Nano (TX)<br/>read, trim, map to 0-255"]
  B --> C["nRF24L01 PA/LNA<br/>CH 108, 1 Mbps"]
  C -. "2.4 GHz, 8-byte packet" .-> D["nRF24L01 PA/LNA<br/>(RX)"]
  D -. "auto-ACK" .-> C
  D --> E["Arduino Nano (RX)<br/>Servo library + failsafe"]
  E --> F["8 outputs<br/>1000-2000 us"]
```

## 2. Transmitter loop

1. **Trim buttons** (D1–D6) are polled. A press moves the stick-centre value by 15 ADC counts, saves `value / 4` to EEPROM and waits 130 ms.
2. **Analog inputs** A0–A5 are read (10-bit, 0–1023).
3. Each analog value goes through `Border_Map()`, which converts it into a single byte `0–255` with the centre at 127/128, optionally reversed.
4. **Switches** D7/D8 are read directly as `0` or `1`.
5. Every ≥ 10 ms the 8-byte `Signal` struct is sent with `radio.write()`.
6. With `DEBUG 1`, channel values are printed every 300 ms and link statistics every 2 s.

### `Border_Map()`

```
val = constrain(val, lower, upper)
if val < middle:  val = map(val, lower, middle, 0, 128)
else:             val = map(val, middle, upper, 128, 255)
return reverse ? 255 - val : val
```

Two-slope mapping lets the stick centre sit at the trim value instead of at exactly 512.

| Channel | lower | middle | upper | reversed | Result |
|---|---|---|---|---|---|
| Roll | 0 | trim 1 (default 512) | 1023 | yes | 127 at centre |
| Pitch | 0 | trim 2 (default 512) | 1023 | yes | 127 at centre |
| Yaw | 0 | trim 3 (default 512) | 1023 | yes | 127 at centre |
| Throttle | 570 | 800 | 1023 | no | 0 at ADC ≤ 570, 128 at 800, 255 at 1023 |
| AUX1 / AUX2 | 0 | 512 | 1023 | yes | 127 at centre |

The throttle limits (570 / 800 / 1023) are fixed constants in the sketch, so they are calibrated for the joystick used in this build.

## 3. The radio packet

`struct Signal` is 8 bytes, sent in this exact byte order (identical in both sketches):

| Byte | Field | Range | Becomes |
|---|---|---|---|
| 0 | `throttle` | 0–255 | CH3 |
| 1 | `pitch` | 0–255 | CH2 |
| 2 | `roll` | 0–255 | CH1 |
| 3 | `yaw` | 0–255 | CH4 |
| 4 | `aux1` | 0–255 | CH5 |
| 5 | `aux2` | 0–255 | CH6 |
| 6 | `aux3` | 0 / 1 | CH7 |
| 7 | `aux4` | 0 / 1 | CH8 |

The nRF24L01 hardware adds its own address matching and CRC. The payload size is fixed with `setPayloadSize(sizeof(Signal))` on both sides.

## 4. Receiver loop

1. `recvData()` drains every packet waiting in the radio FIFO. The last packet wins, and `lastRecvTime` is updated.
2. If `millis() - lastRecvTime > 1000`, the failsafe calls `ResetData()`.
3. All eight outputs are refreshed with `writeMicroseconds()`.
4. With `DEBUG 1`, packets per second, packet total, packet age, all channel values and the NRF status are printed.

### Value to pulse width

`pulse = map(value, 0, 255, 1000, 2000)` (Arduino integer arithmetic)

| Value | Pulse |
|---|---|
| 0 | 1000 µs |
| 127 (centre) | 1498 µs |
| 128 | 1501 µs |
| 255 | 2000 µs |

CH7 and CH8 are two-state: `1 → 2000 µs`, `0 → 1000 µs`.

## 5. Failsafe

| Output | Failsafe value | Pulse |
|---|---|---|
| CH1 Roll | 127 | 1498 µs |
| CH2 Pitch | 127 | 1498 µs |
| CH3 Throttle | 0 | 1000 µs |
| CH4 Yaw | 127 | 1498 µs |
| CH5 AUX1 | 0 | 1000 µs |
| CH6 AUX2 | 0 | 1000 µs |
| CH7 AUX3 | 0 | 1000 µs |
| CH8 AUX4 | 0 | 1000 µs |

* Triggered after **more than 1000 ms** without a received packet.
* The receiver starts with the same values, so outputs are in the failsafe state from power-up until the first packet arrives.
* Recovery is automatic: the first new packet overwrites the failsafe values.
* The failsafe is a fixed software behaviour; it is not configurable from the transmitter.

## 6. Auto-ACK and retries

Both sides use `setAutoAck(true)` and `setRetries(5, 15)`: a retry delay of (5 + 1) × 250 µs = 1500 µs and up to 15 retries. The transmitter counts the result of every `radio.write()`; with `DEBUG 1` it prints `ACK OK` and `FAIL` counts every 2 seconds. With `USE_ACK 0` on **both** sides, auto-ACK is disabled and the link counters are not printed.

## 7. Behaviour notes

* **Trim presses pause transmission.** Each trim step ends with `delay(130)`, so while a trim button is held the transmitter sends only about 7 packets per second. The 1-second failsafe is not triggered, but control updates slow down during that time.
* **Trim range** is 280–630 ADC counts in steps of 15. EEPROM stores `value / 4`, so a restored value can differ from the live value by up to 3 counts.
* **Switch polarity:** a switch closed to GND sends 0 (1000 µs); an open switch sends 1 (2000 µs).
* **RF channel 108** is 2508 MHz. Many regions restrict licence-exempt 2.4 GHz use to 2483.5 MHz and below (nRF24 channel 83). Check your local regulations.
* **Range:** the radio module is rated for up to 2.5 km in ideal open line-of-sight conditions. Real range depends on antenna, surroundings, supply quality and data rate; this project uses 1 Mbps.
* **Expected packet rate** is at most ~100 packets/s (10 ms minimum interval). Actual rate depends on loop time, retries and trim button use.
