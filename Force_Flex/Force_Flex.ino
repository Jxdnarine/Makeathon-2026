// ----------------------------
// Raspberry Pi Pico Flex/Force Sensor Example
// ----------------------------

const int sensorPin = 26;    // GP26 / ADC0
const int numReadings = 10;  // number of samples for smoothing

int readings[numReadings];   // array to store readings
int readIndex = 0;           // current index
long total = 0;              // sum of readings
int average = 0;             // average reading

int sensorMin = 65535;       // auto-calibrated min
int sensorMax = 0;           // auto-calibrated max

void setup() {
  Serial.begin(9600);
  Serial.println("Starting sensor calibration...");

  // initialize all readings to 0
  for (int i = 0; i < numReadings; i++) {
    readings[i] = 0;
  }

  // Auto-calibrate for 2 seconds
  long startTime = millis();
  while (millis() - startTime < 2000) {
    int val = analogRead(sensorPin);
    if (val < sensorMin) sensorMin = val;
    if (val > sensorMax) sensorMax = val;
  }

  Serial.print("Calibrated Min: "); Serial.println(sensorMin);
  Serial.print("Calibrated Max: "); Serial.println(sensorMax);
  Serial.println("Sensor ready!");
}

void loop() {
  // subtract oldest reading
  total = total - readings[readIndex];

  // read the sensor
  readings[readIndex] = analogRead(sensorPin);

  // add new reading to total
  total = total + readings[readIndex];

  // advance index
  readIndex = readIndex + 1;
  if (readIndex >= numReadings) readIndex = 0;

  // calculate average
  average = total / numReadings;

  // map to 0-100%
  int percent = map(average, sensorMin, sensorMax, 0, 100);
  percent = constrain(percent, 0, 100);

  // print values
  Serial.print("Raw: "); Serial.print(average);
  Serial.print(" | Percent: "); Serial.print(percent); Serial.println("%");

  delay(50); // 50ms update
}