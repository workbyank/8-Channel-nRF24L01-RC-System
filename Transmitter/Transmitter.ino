// 8 Channel Transmitter + Trims + Serial Monitor
#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <EEPROM.h>

// ===== SETTINGS (TX aur RX me bilkul same rakho) =====
#define DEBUG    1                // 1 = Serial ON (trim button 1 / D1 band) | 0 = Serial OFF
#define RF_CH    108              // pehle 76 tha (WiFi se door)
#define RF_RATE  RF24_1MBPS
#define RF_PA    RF24_PA_HIGH     // zarurat ho to RF24_PA_MAX
#define USE_ACK  1                // TX aur RX dono me same (1 ya 0)
// ======================================================

const byte addr[6] = "00001";     // TX aur RX me same
RF24 radio(9, 10);                // CE = D9, CSN = D10

#define trimbut_1 1   // D1 (Serial TX se conflict, DEBUG me band)
#define trimbut_2 2
#define trimbut_3 3
#define trimbut_4 4
#define trimbut_5 5
#define trimbut_6 6

int tvalue1, tvalue2, tvalue3;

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

unsigned long okCount = 0, failCount = 0;

int loadTrim(int a) {
  int v = EEPROM.read(a) * 4;
  if (v < 280 || v > 630) v = 512;
  return v;
}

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

int Border_Map(int val, int lower, int middle, int upper, bool reverse) {
  val = constrain(val, lower, upper);
  if (val < middle) val = map(val, lower, middle, 0, 128);
  else              val = map(val, middle, upper, 128, 255);
  return (reverse ? 255 - val : val);
}

#if DEBUG
void printNrf() {
  if (!radio.isChipConnected()) {
    Serial.println(F("NRF: NOT CONNECTED (wiring / 3.3V / capacitor check karo)"));
  } else if (radio.getChannel() != RF_CH || radio.getDataRate() != RF_RATE) {
    Serial.println(F("NRF: chip mila par settings galat (power check karo)"));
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
  if (!started) Serial.println(F("NRF: NOT CONNECTED (begin fail)"));
  else          printNrf();
  Serial.println(F("Trim button 1 (D1) DEBUG me band hai\n"));
#else
  pinMode(trimbut_1, INPUT_PULLUP);
#endif
  pinMode(trimbut_2, INPUT_PULLUP);
  pinMode(trimbut_3, INPUT_PULLUP);
  pinMode(trimbut_4, INPUT_PULLUP);
  pinMode(trimbut_5, INPUT_PULLUP);
  pinMode(trimbut_6, INPUT_PULLUP);
  pinMode(7, INPUT_PULLUP);
  pinMode(8, INPUT_PULLUP);

  tvalue1 = loadTrim(1);
  tvalue2 = loadTrim(3);
  tvalue3 = loadTrim(5);
}

void loop() {
  // ---- Trims ----
#if !DEBUG
  if (digitalRead(trimbut_1) == LOW && tvalue1 < 630) { tvalue1 += 15; EEPROM.write(1, tvalue1 / 4); delay(130); }
#endif
  if (digitalRead(trimbut_2) == LOW && tvalue1 > 280) { tvalue1 -= 15; EEPROM.write(1, tvalue1 / 4); delay(130); }
  if (digitalRead(trimbut_3) == LOW && tvalue2 < 630) { tvalue2 += 15; EEPROM.write(3, tvalue2 / 4); delay(130); }
  if (digitalRead(trimbut_4) == LOW && tvalue2 > 280) { tvalue2 -= 15; EEPROM.write(3, tvalue2 / 4); delay(130); }
  if (digitalRead(trimbut_5) == LOW && tvalue3 < 630) { tvalue3 += 15; EEPROM.write(5, tvalue3 / 4); delay(130); }
  if (digitalRead(trimbut_6) == LOW && tvalue3 > 280) { tvalue3 -= 15; EEPROM.write(5, tvalue3 / 4); delay(130); }

  // ---- Channels ----
  int rRoll = analogRead(A3);
  int rPit  = analogRead(A2);
  int rThr  = analogRead(A1);
  int rYaw  = analogRead(A0);
  int rA1   = analogRead(A4);
  int rA2   = analogRead(A5);

  data.roll     = Border_Map(rRoll, 0, tvalue1, 1023, true);
  data.pitch    = Border_Map(rPit,  0, tvalue2, 1023, true);
  data.throttle = Border_Map(rThr,  570, 800, 1023, false);
  data.yaw      = Border_Map(rYaw,  0, tvalue3, 1023, true);
  data.aux1     = Border_Map(rA1,   0, 512, 1023, true);
  data.aux2     = Border_Map(rA2,   0, 512, 1023, true);
  data.aux3     = digitalRead(7);
  data.aux4     = digitalRead(8);

  // ---- Send (~100 packets/sec) ----
  static unsigned long lastSend = 0;
  if (millis() - lastSend >= 10) {
    lastSend = millis();
    bool ok = radio.write(&data, sizeof(Signal));
    if (ok) okCount++; else failCount++;
  }

#if DEBUG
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
