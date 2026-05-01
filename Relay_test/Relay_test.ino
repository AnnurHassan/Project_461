// Relay Module Code
// Arduino Uno / Nano

#define RELAY_PIN 8

void setup() {
  pinMode(RELAY_PIN, OUTPUT);
}

void loop() {
  digitalWrite(RELAY_PIN, LOW);   // Relay ON (many modules are active LOW)
  delay(2000);

  digitalWrite(RELAY_PIN, HIGH);  // Relay OFF
  delay(2000);
}