// MQ-2 Gas Sensor Code
// Arduino Uno / Nano

#define MQ2_PIN A3

int gasValue;

void setup() {
  Serial.begin(9600);
}

void loop() {
  gasValue = analogRead(MQ2_PIN);

  Serial.print("Gas Sensor Value: ");
  Serial.print(gasValue);

  // Threshold detection
  if (gasValue > 400) {
    Serial.println(", Gas/Smoke Detected!");
  } else {
    Serial.println(", Air Normal");
  }

  delay(100);
}