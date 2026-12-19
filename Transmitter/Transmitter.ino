/*
 * ============================================================================
 *  8-Channel nRF24L01 RC Transmitter
 * ============================================================================
 *  Designed and Developed by Ankit
 *
 *  Platform : Arduino Nano (ATmega328P)
 *  Radio    : nRF24L01 (PA/LNA)
 *  Library  : RF24 by TMRh20
 *
 *  Features
 *    - 8 channels: 4 analog sticks, 2 analog potentiometers, 2 digital switches
 *    - 3 trim axes (6 trim buttons) stored in EEPROM
 *    - ~100 packets per second with hardware auto-acknowledgement
 *    - Optional Serial Monitor diagnostics (DEBUG flag)
 *
 *  Pin Map
 *    Channel  Function        Pin
 *    -------  --------------  -----
 *    CH1      Roll            A3
 *    CH2      Pitch           A2
 *    CH3      Throttle        A1
 *    CH4      Yaw             A0
 *    CH5      AUX1 (pot 1)    A6
 *    CH6      AUX2 (pot 2)    A7
 *    CH7      AUX3 (switch)   D7
 *    CH8      AUX4 (switch)   D8
 *
 *    Trim 1 (roll +)    D1   (unavailable while DEBUG = 1)
 *    Trim 2 (roll -)    D2
 *    Trim 3 (pitch +)   D3
 *    Trim 4 (pitch -)   D4
 *    Trim 5 (yaw +)     D5
 *    Trim 6 (yaw -)     D6
 *
 *    nRF24L01   CE = D9, CSN = D10, SCK = D13, MOSI = D11, MISO = D12
 *
 *  Notes
 *    - A6 and A7 are analog-only inputs on the Arduino Nano.
 *    - All RF settings below must match the receiver exactly.
 * ============================================================================
 */

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <EEPROM.h>

// ============================== USER SETTINGS ===============================
// These values must be identical on the transmitter and the receiver.
#define DEBUG    0                // 1 = Serial diagnostics ON (trim button 1 / D1 disabled)
                                  // 0 = Serial diagnostics OFF
#define RF_CH    108              // RF channel (chosen away from common Wi-Fi channels)
#define RF_RATE  RF24_1MBPS       // Air data rate
#define RF_PA    RF24_PA_HIGH     // Power level (use RF24_PA_MAX if more range is needed)
#define USE_ACK  1                // 1 = auto-acknowledgement ON, 0 = OFF (must match receiver)
// ============================================================================

const byte addr[6] = "00001";     // Pipe address (must match receiver)
RF24 radio(9, 10);                // CE = D9, CSN = D10

// Trim button pins
#define trimbut_1 1               // D1 shares the Serial TX line (disabled when DEBUG = 1)
#define trimbut_2 2
#define trimbut_3 3
#define trimbut_4 4
#define trimbut_5 5
#define trimbut_6 6

// Current trim centre values (raw ADC scale, 0-1023)
int tvalue1, tvalue2, tvalue3;

// Data packet sent to the receiver (8 bytes)
struct Signal {
  byte throttle;
  byte pitch;
  byte roll;
  byte yaw;
  byte aux1;
  byte aux2;
  byte aux3;
  byte aux4;
};
Signal data;

// Link statistics (reported only when DEBUG = 1)
unsigned long okCount = 0, failCount = 0;

// Loads a trim value from EEPROM. Falls back to the centre value (512)
// if the stored value is outside the valid range.
int loadTrim(int a) {
  int v = EEPROM.read(a) * 4;
  if (v < 280 || v > 630) v = 512;
  return v;
}

// Sets all channels to safe default values.
void ResetData() {
  data.throttle = 0;
  data.pitch = 127;
  data.roll = 127;
  data.yaw = 127;
  data.aux1 = 0;
  data.aux2 = 0;
  data.aux3 = 0;
  data.aux4 = 0;
}

// Maps a raw ADC reading to 0-255 using a custom centre point (middle),
// so that trims shift the stick centre without changing the end points.
int Border_Map(int val, int lower, int middle, int upper, bool reverse) {
  val = constrain(val, lower, upper);
  if (val < middle) val = map(val, lower, middle, 0, 128);
  else              val = map(val, middle, upper, 128, 255);
  return (reverse ? 255 - val : val);
}

#if DEBUG
// Reports the nRF24L01 connection state on the Serial Monitor.
void printNrf() {
  if (!radio.isChipConnected()) {
    Serial.println(F("NRF: NOT CONNECTED (check wiring, 3.3V supply and capacitor)"));
  } else if (radio.getChannel() != RF_CH || radio.getDataRate() != RF_RATE) {
    Serial.println(F("NRF: chip detected but settings are wrong (check power supply)"));
  } else {
    Serial.println(F("NRF: CONNECTED, OK"));
  }
}
#endif

void setup() {
#if DEBUG
  Serial.begin(115200);
  delay(500);
  Serial.println(F("\n=== 8CH TX ==="));
#endif

  // ---- Radio configuration ----
  bool started = radio.begin();
  radio.setChannel(RF_CH);
  radio.setDataRate(RF_RATE);
  radio.setPALevel(RF_PA);
  radio.setPayloadSize(sizeof(Signal));
#if USE_ACK
  radio.setAutoAck(true);
  radio.setRetries(5, 15);
#else
  radio.setAutoAck(false);
#endif
  radio.openWritingPipe(addr);
  radio.stopListening();
  ResetData();

#if DEBUG
  if (!started) Serial.println(F("NRF: NOT CONNECTED (begin failed)"));
  else          printNrf();
  Serial.println(F("Trim button 1 (D1) is disabled in DEBUG mode\n"));
#else
  pinMode(trimbut_1, INPUT_PULLUP);
#endif

  // ---- Inputs ----
  pinMode(trimbut_2, INPUT_PULLUP);
  pinMode(trimbut_3, INPUT_PULLUP);
  pinMode(trimbut_4, INPUT_PULLUP);
  pinMode(trimbut_5, INPUT_PULLUP);
  pinMode(trimbut_6, INPUT_PULLUP);
  pinMode(7, INPUT_PULLUP);       // AUX3 switch
  pinMode(8, INPUT_PULLUP);       // AUX4 switch

  // ---- Restore saved trims ----
  tvalue1 = loadTrim(1);          // Roll
  tvalue2 = loadTrim(3);          // Pitch
  tvalue3 = loadTrim(5);          // Yaw
}

void loop() {
  // ---------------------------- Trim buttons ------------------------------
  // Each press changes the trim by 15 counts and saves it to EEPROM.
#if !DEBUG
  if (digitalRead(trimbut_1) == LOW && tvalue1 < 630) { tvalue1 += 15; EEPROM.write(1, tvalue1 / 4); delay(130); }
#endif
  if (digitalRead(trimbut_2) == LOW && tvalue1 > 280) { tvalue1 -= 15; EEPROM.write(1, tvalue1 / 4); delay(130); }
  if (digitalRead(trimbut_3) == LOW && tvalue2 < 630) { tvalue2 += 15; EEPROM.write(3, tvalue2 / 4); delay(130); }
  if (digitalRead(trimbut_4) == LOW && tvalue2 > 280) { tvalue2 -= 15; EEPROM.write(3, tvalue2 / 4); delay(130); }
  if (digitalRead(trimbut_5) == LOW && tvalue3 < 630) { tvalue3 += 15; EEPROM.write(5, tvalue3 / 4); delay(130); }
  if (digitalRead(trimbut_6) == LOW && tvalue3 > 280) { tvalue3 -= 15; EEPROM.write(5, tvalue3 / 4); delay(130); }

  // ---------------------------- Read analog inputs ------------------------
  int rRoll = analogRead(A3);
  int rPit  = analogRead(A2);
  int rThr  = analogRead(A1);
  int rYaw  = analogRead(A0);
  int rA1   = analogRead(A6);     // Pot 1 (AUX1)
  int rA2   = analogRead(A7);     // Pot 2 (AUX2)

  // ---------------------------- Build the packet --------------------------
  data.roll     = Border_Map(rRoll, 0, tvalue1, 1023, true);
  data.pitch    = Border_Map(rPit,  0, tvalue2, 1023, true);
  data.throttle = Border_Map(rThr,  570, 800, 1023, false);
  data.yaw      = Border_Map(rYaw,  0, tvalue3, 1023, true);
  data.aux1     = Border_Map(rA1,   0, 512, 1023, true);
  data.aux2     = Border_Map(rA2,   0, 512, 1023, true);
  data.aux3     = digitalRead(7);
  data.aux4     = digitalRead(8);

  // ---------------------------- Transmit (~100 packets/s) -----------------
  static unsigned long lastSend = 0;
  if (millis() - lastSend >= 10) {
    lastSend = millis();
    bool ok = radio.write(&data, sizeof(Signal));
    if (ok) okCount++; else failCount++;
  }

#if DEBUG
  // ---------------------------- Serial diagnostics ------------------------
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 300) {
    lastPrint = millis();
    Serial.print(F("CH1 ROLL:")); Serial.print(data.roll);
    Serial.print(F(" CH2 PITCH:")); Serial.print(data.pitch);
    Serial.print(F(" CH3 THR:")); Serial.print(data.throttle);
    Serial.print(F(" CH4 YAW:")); Serial.print(data.yaw);
    Serial.print(F(" CH5:")); Serial.print(data.aux1);
    Serial.print(F(" CH6:")); Serial.print(data.aux2);
    Serial.print(F(" CH7:")); Serial.print(data.aux3);
    Serial.print(F(" CH8:")); Serial.println(data.aux4);
  }

  static unsigned long lastStat = 0;
  if (millis() - lastStat >= 2000) {
    lastStat = millis();
    printNrf();
#if USE_ACK
    Serial.print(F("LINK: ACK OK=")); Serial.print(okCount);
    Serial.print(F("  FAIL=")); Serial.println(failCount);
    okCount = failCount = 0;
#endif
  }
#endif
}
