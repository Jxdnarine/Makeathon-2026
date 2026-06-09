#include <Wire.h>
#include <LIS3MDL.h>

LIS3MDL mag;

// -------- Flex Sensor --------
const int flexPin = 34;
const int numSamples = 10;

int readings[numSamples];
int readIndex = 0;
long total = 0;
int flexMin = 4095;
int flexMax = 0;

// Angle range (change if needed)
const int minAngle = 0;
const int maxAngle = 120;

void setup() {
  Serial.begin(115200);
  delay(1000);

  analogSetAttenuation(ADC_11db);

  Wire.begin(21, 22);

  if (!mag.init()) {
    Serial.println("Magnetometer not detected!");
    while (1);
  }

  mag.enableDefault();

  for (int i = 0; i < numSamples; i++) {
    readings[i] = 0;
  }

  // Auto calibrate flex (2 sec)
  Serial.println("Calibrating flex...");
  long startTime = millis();
  while (millis() - startTime < 2000) {
    int val = analogRead(flexPin);
    if (val < flexMin) flexMin = val;
    if (val > flexMax) flexMax = val;
  }

  Serial.println("Angle(deg) LoadIndex X Y Z Heading");
}

void loop() {

  // ===== FLEX SENSOR =====
  total -= readings[readIndex];
  readings[readIndex] = analogRead(flexPin);
  total += readings[readIndex];
  int flex = analogRead(flexPin);


  readIndex++;
  if (readIndex >= numSamples) readIndex = 0;

  int average = total / numSamples;

  int flexPercent = map(average, flexMin, flexMax, 0, 100);
  flexPercent = constrain(flexPercent, 0, 100);

  // Convert to Angle
  int angle = map(flexPercent, 0, 100, minAngle, maxAngle);

  // Load Index (scaled strain level)
  int loadIndex = flexPercent;

  // ===== MAGNETOMETER =====
  mag.read();

  float heading = atan2(mag.m.y, mag.m.x) * 180.0 / PI;
  if (heading < 0) heading += 360.0;

  // ===== SERIAL PLOTTER OUTPUT =====
  Serial.print("Angle(deg): ");
  Serial.print(flex);

  Serial.print("  LoadIndex: ");
  Serial.print(loadIndex);

  Serial.print("  X: ");
  Serial.print(mag.m.x);

  Serial.print("  Y: ");
  Serial.print(mag.m.y);

  Serial.print("  Z: ");
  Serial.print(mag.m.z);

  Serial.print("  Heading: ");
  Serial.println(heading);

  delay(100);
}