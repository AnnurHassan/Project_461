#include <Servo.h>

// Servo centers on startup, then sweeps min to max

Servo myServo;

#define SERVO_PIN 9
#define MIN_ANGLE 0
#define MAX_ANGLE 180
#define CENTER_ANGLE 90

void setup() {
  myServo.attach(SERVO_PIN);

  // Center servo at startup
  myServo.write(CENTER_ANGLE);
  delay(1000);
}

void loop() {

  myServo.write(CENTER_ANGLE);
  delay(1000);

  // Sweep from minimum to maximum
  for (int angle = MIN_ANGLE; angle <= MAX_ANGLE; angle++) {
    myServo.write(angle);
    delay(15);
  }

  // Sweep from maximum back to minimum
  for (int angle = MAX_ANGLE; angle >= MIN_ANGLE; angle--) {
    myServo.write(angle);
    delay(15);
  }

  delay(1000);
}