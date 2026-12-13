// 8 Channel Receiver + Serial Monitor + Failsafe
#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <Servo.h>

// ===== SETTINGS (TX ke bilkul same) =====
#define DEBUG    1                // 1 = Serial ON (CH1 pin = A0) | 0 = Serial OFF (CH1 pin = D0)
#define RF_CH    108              // pehle 76 tha
#define RF_RATE  RF24_1MBPS
#define RF_PA    RF24_PA_HIGH     // TX ke same
#define USE_ACK  1
// ========================================

#if DEBUG
  #define CH1_PIN A0
#else
  #define CH1_PIN 0
#endif

const byte addr[6] = "00001";     // TX ke same
RF24 radio(9, 10);                // CE = D9, CSN = D10

Servo ch1, ch2, ch3, ch4, ch5, ch6, ch7, ch8;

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

unsigned long lastRecvTime = 0;
unsigned long packetCount = 0, ppsCount = 0;
unsigned int pps = 0;
bool everReceived = false;

void ResetData() {
  data.throttle = 0;
  data.roll = 127;
  data.pitch = 127;
  data.yaw = 127;
  data.aux1 = 0;
  data.aux2 = 0;
  data.aux3 = 0;
  data.aux4 = 0;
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
  Serial.println(F("\n=== 8CH RX ==="));
#endif

  ch1.attach(CH1_PIN);
  ch2.attach(2);
  ch3.attach(3);
  ch4.attach(4);
  ch5.attach(5);
  ch6.attach(6);
  ch7.attach(7);
  ch8.attach(8);

  ResetData();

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
  radio.openReadingPipe(1, addr);
  radio.startListening();

#if DEBUG
  if (!started) Serial.println(F("NRF: NOT CONNECTED (begin fail)"));
  else          printNrf();
  Serial.println(F("CH1 servo signal DEBUG me A0 pe hai (D0 Serial RX hai)"));
  Serial.println(F("Transmitter ON karo...\n"));
#endif
}

void recvData() {
  while (radio.available()) {
    radio.read(&data, sizeof(Signal));
    lastRecvTime = millis();
    everReceived = true;
    packetCount++;
    ppsCount++;
  }
}

void loop() {
  recvData();
  unsigned long now = millis();

  bool signalLost = (now - lastRecvTime > 1000);
  if (signalLost) ResetData();   // failsafe

  ch1.writeMicroseconds(map(data.roll,     0, 255, 1000, 2000));
  ch2.writeMicroseconds(map(data.pitch,    0, 255, 1000, 2000));
  ch3.writeMicroseconds(map(data.throttle, 0, 255, 1000, 2000));
  ch4.writeMicroseconds(map(data.yaw,      0, 255, 1000, 2000));
  ch5.writeMicroseconds(map(data.aux1,     0, 255, 1000, 2000));
  ch6.writeMicroseconds(map(data.aux2,     0, 255, 1000, 2000));
  ch7.writeMicroseconds(data.aux3 ? 2000 : 1000);
  ch8.writeMicroseconds(data.aux4 ? 2000 : 1000);

#if DEBUG
  static unsigned long lastPps = 0;
  if (now - lastPps >= 1000) {
    lastPps = now;
    pps = ppsCount;
    ppsCount = 0;
  }

  static unsigned long lastPrint = 0;
  if (now - lastPrint >= 500) {
    lastPrint = now;
    if (signalLost) {
      if (everReceived) Serial.print(F("SIGNAL: LOST (failsafe)"));
      else              Serial.print(F("SIGNAL: NOT RECEIVED YET"));
    } else {
      Serial.print(F("SIGNAL: RECEIVING ")); Serial.print(pps); Serial.print(F(" pkt/s"));
    }
    Serial.print(F(" | total:")); Serial.print(packetCount);
    Serial.print(F(" | age:"));   Serial.print(now - lastRecvTime); Serial.print(F("ms"));
    Serial.print(F(" || CH1:")); Serial.print(data.roll);
    Serial.print(F(" CH2:"));    Serial.print(data.pitch);
    Serial.print(F(" CH3:"));    Serial.print(data.throttle);
    Serial.print(F(" CH4:"));    Serial.print(data.yaw);
    Serial.print(F(" CH5:"));    Serial.print(data.aux1);
    Serial.print(F(" CH6:"));    Serial.print(data.aux2);
    Serial.print(F(" CH7:"));    Serial.print(data.aux3);
    Serial.print(F(" CH8:"));    Serial.println(data.aux4);
  }

  static unsigned long lastNrf = 0;
  if (now - lastNrf >= 3000) {
    lastNrf = now;
    printNrf();
  }
#endif
}
