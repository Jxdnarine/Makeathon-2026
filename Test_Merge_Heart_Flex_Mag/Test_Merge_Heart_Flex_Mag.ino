/*
   ESP32 Multi-Sensor - HEART LOCKED VERSION
   Stable heart logic + clean spaced output
*/

#include <Wire.h>
#include <LIS3MDL.h>
#include "MAX30105.h"
#include "heartRate.h"

LIS3MDL mag;
MAX30105 particleSensor;

// ================= FLEX =================
const int flexPin = 34;
const int numSamples = 10;
int readings[numSamples];
int readIndex = 0;
long total = 0;
int flexMin = 4095;
int flexMax = 0;
const int minAngle = 0;
const int maxAngle = 120;

// ================= HEART (UNCHANGED LOGIC) =================
const byte RATE_SIZE = 8;
byte rates[RATE_SIZE];
byte rateSpot = 0;
byte rateCount = 0;
long lastBeat = 0;

float beatsPerMinute = 0;
int beatAvg = 0;

const long IR_THRESHOLD = 50000;
const int BPM_MIN = 40;
const int BPM_MAX = 180;
const long DEBOUNCE_MS = 300;

const byte IR_SMOOTH_SIZE = 4;
long irBuffer[IR_SMOOTH_SIZE];
byte irSpot = 0;

long smoothedIR() {
  long sum = 0;
  for (byte i = 0; i < IR_SMOOTH_SIZE; i++)
    sum += irBuffer[i];
  return sum / IR_SMOOTH_SIZE;
}

void setup() {

  Serial.begin(115200);
  delay(1000);

  analogSetAttenuation(ADC_11db);
  Wire.begin(21, 22);

  // HEART FIRST
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30102 not found!");
    while (1);
  }

  particleSensor.setup();
  particleSensor.setPulseAmplitudeRed(0x0A);
  particleSensor.setPulseAmplitudeGreen(0);
  particleSensor.setPulseAmplitudeIR(0x1F);

  for (byte i = 0; i < IR_SMOOTH_SIZE; i++)
    irBuffer[i] = particleSensor.getIR();

  // MAG
  if (!mag.init()) {
    Serial.println("Magnetometer not detected!");
    while (1);
  }
  mag.enableDefault();

  // FLEX
  for (int i = 0; i < numSamples; i++)
    readings[i] = 0;

  long startTime = millis();
  while (millis() - startTime < 2000) {
    int val = analogRead(flexPin);
    if (val < flexMin) flexMin = val;
    if (val > flexMax) flexMax = val;
  }

  Serial.println("\nSystem Ready.\n");
}

// =====================================================
void updateHeart() {

  irBuffer[irSpot++] = particleSensor.getIR();
  irSpot %= IR_SMOOTH_SIZE;
  long irValue = smoothedIR();

  if (irValue < IR_THRESHOLD) {
    rateSpot = 0;
    rateCount = 0;
    beatsPerMinute = 0;
    beatAvg = 0;
    return;
  }

  if (checkForBeat(irValue)) {

    long now = millis();
    long delta = now - lastBeat;

    if (delta < DEBOUNCE_MS)
      return;

    lastBeat = now;
    beatsPerMinute = 60.0 / (delta / 1000.0);

    if (beatsPerMinute >= BPM_MIN && beatsPerMinute <= BPM_MAX) {

      rates[rateSpot++] = (byte)beatsPerMinute;
      rateSpot %= RATE_SIZE;

      if (rateCount < RATE_SIZE)
        rateCount++;

      long sum = 0;
      for (byte x = 0; x < rateCount; x++) {
        int idx = ((int)rateSpot - 1 - x + RATE_SIZE) % RATE_SIZE;
        sum += rates[idx];
      }
      beatAvg = sum / rateCount;
    }
  }
}

// =====================================================
void loop() {

  // ===== HEART =====
  updateHeart();
  long irValue = smoothedIR();

  // ===== FLEX =====
  total -= readings[readIndex];
  readings[readIndex] = analogRead(flexPin);
  total += readings[readIndex];
  readIndex = (readIndex + 1) % numSamples;

  int average = total / numSamples;
  int flexPercent = constrain(map(average, flexMin, flexMax, 0, 100), 0, 100);
  int angle = map(flexPercent, 0, 100, minAngle, maxAngle);

  // ===== MAG =====
  mag.read();
  float heading = atan2(mag.m.y, mag.m.x) * 180.0 / PI;
  if (heading < 0) heading += 360;

  // ===== CLEAN SPACED OUTPUT =====
  Serial.println("--------------------------------------------------");

  Serial.print("IR Value:        ");
  Serial.println(irValue);

  Serial.print("BPM:             ");
  Serial.println(beatsPerMinute, 1);

  Serial.print("Average BPM:     ");
  Serial.println(beatAvg);

  Serial.println();

  Serial.print("Flex Angle (°):  ");
  Serial.println(angle);

  Serial.print("Load Intensity:  ");
  Serial.print(flexPercent);
  Serial.println("%");

  Serial.println();

  Serial.print("Mag X:           ");
  Serial.println(mag.m.x);

  Serial.print("Mag Y:           ");
  Serial.println(mag.m.y);

  Serial.print("Mag Z:           ");
  Serial.println(mag.m.z);

  Serial.print("Heading (°):     ");
  Serial.println(heading, 1);

  Serial.println("--------------------------------------------------\n");

  delay(20);
}