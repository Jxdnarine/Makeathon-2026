#include <Wire.h>
#include <LIS3MDL.h>

LIS3MDL mag;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Start I2C on ESP32 (SDA = 21, SCL = 22)
  Wire.begin(21, 22);

  if (!mag.init()) {
    Serial.println("Failed to detect LIS3MDL! Check wiring.");
    while (1);
  }

  mag.enableDefault();  // ±4 gauss, 155 Hz

  Serial.println("LIS3MDL ready.");
}

void loop() {
  mag.read();

  Serial.print("X: ");
  Serial.print(mag.m.x);
  Serial.print("  Y: ");
  Serial.print(mag.m.y);
  Serial.print("  Z: ");
  Serial.print(mag.m.z);

  // Compute heading (compass direction)
  float heading = atan2(mag.m.y, mag.m.x) * 180.0 / PI;
  if (heading < 0) heading += 360.0;

  Serial.print("  | Heading: ");
  Serial.print(heading);
  Serial.println("°");

  delay(500);
}