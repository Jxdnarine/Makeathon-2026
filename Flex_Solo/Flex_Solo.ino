// ===== Smart Athletic Sleeve - Flex Sensor =====

const int flexPin = 34;

// CHANGE THESE AFTER FIRST TEST
int flexMin = 1200;   // Straight value
int flexMax = 30000;   // Fully bent value

// Smoothing settings
const int numSamples = 10;

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Improve ADC accuracy for 0–3.3V range
  analogSetAttenuation(ADC_11db);

  Serial.println("Flex Sensor Ready...");
}

void loop() {

  // ---- Read & Average (Smooth signal) ----
  long total = 0;
  for(int i = 0; i < numSamples; i++) {
    total += analogRead(flexPin);
    delay(5);
  }

  int flexValue = total / numSamples;

  // ---- Convert to Percentage ----
  int bendPercent = map(flexValue, flexMin, flexMax, 0, 100);
  bendPercent = constrain(bendPercent, 0, 100);

  // ---- Print Everything ----
  Serial.print("Raw: ");
  Serial.print(flexValue);
  Serial.print(" | Bend %: ");
  Serial.println(bendPercent);

  delay(200);
}