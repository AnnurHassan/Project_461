#include <Servo.h>

#define M1A 13
#define M1B 12
#define M2A 11
#define M2B 10
#define MotorSpeed 3

#define flameL A0
#define flameC A1
#define flameR A2
#define smokeSensor A3

#define servoPin 9
#define relayPin 8

#define trigPin 6
#define echoPin 5

#define Servo_Center 90
#define Servo_Min 60
#define Servo_Max 120

Servo Fire_Hose;

// =====================================
// Motor Functions
// =====================================

void Forward() {
  digitalWrite(M1A, LOW);
  digitalWrite(M1B, HIGH);
  digitalWrite(M2A, HIGH);
  digitalWrite(M2B, LOW);
}

void Backward() {
  digitalWrite(M1A, HIGH);
  digitalWrite(M1B, LOW);
  digitalWrite(M2A, LOW);
  digitalWrite(M2B, HIGH);
}

void Right() {
  digitalWrite(M1A, LOW);
  digitalWrite(M1B, HIGH);
  digitalWrite(M2A, LOW);
  digitalWrite(M2B, HIGH);
}

void Left() {
  digitalWrite(M1A, HIGH);
  digitalWrite(M1B, LOW);
  digitalWrite(M2A, HIGH);
  digitalWrite(M2B, LOW);
}

void Stop() {
  digitalWrite(M1A, LOW);
  digitalWrite(M1B, LOW);
  digitalWrite(M2A, LOW);
  digitalWrite(M2B, LOW);
}

// =====================================
// Pump Functions
// =====================================

void Flooding(bool status) {
  if (status) {
    digitalWrite(relayPin, LOW);
  } else {
    digitalWrite(relayPin, HIGH);
  }
}

// =====================================
// Servo Sweep
// =====================================

void Hose_sweep(int startAngle, int endAngle, int stepValue) {

  if (stepValue > 0) {
    for (int angle = startAngle; angle <= endAngle; angle += stepValue) {
      Fire_Hose.write(angle);
      delay(20);
    }
  } else {
    for (int angle = startAngle; angle >= endAngle; angle += stepValue) {
      Fire_Hose.write(angle);
      delay(20);
    }
  }
}

// =====================================
// Ultrasonic
// =====================================

long DistanceCM() {

  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);
  long distance = duration * 0.034 / 2;

  return distance;
}

// =====================================
// Flame Detection Helper
// =====================================

bool FireDetected() {

  if (analogRead(flameL) <= 250) return true;
  if (analogRead(flameC) <= 350) return true;
  if (analogRead(flameR) <= 250) return true;

  return false;
}

// =====================================
// Dynamic Movement Delay
// Returns true if fire detected
// =====================================

bool SmartMove(int moveTime) {

  for (int t = 0; t < moveTime; t += 20) {

    delay(20);

    if (FireDetected()) {
      Stop();
      return true;
    }
  }

  return false;
}

// =====================================
// Setup
// =====================================

void setup() {

  Serial.begin(9600);

  pinMode(M1A, OUTPUT);
  pinMode(M1B, OUTPUT);
  pinMode(M2A, OUTPUT);
  pinMode(M2B, OUTPUT);
  pinMode(MotorSpeed, OUTPUT);

  pinMode(relayPin, OUTPUT);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(flameL, INPUT);
  pinMode(flameC, INPUT);
  pinMode(flameR, INPUT);
  pinMode(smokeSensor, INPUT);

  analogWrite(MotorSpeed, 255);

  Flooding(false);
  Stop();

  Fire_Hose.attach(servoPin);
  Fire_Hose.write(Servo_Center);
}

// =====================================
// Main Loop
// =====================================

void loop() {

  int left_flame   = analogRead(flameL);
  int center_flame = analogRead(flameC);
  int right_flame  = analogRead(flameR);
  int smoke_status = analogRead(smokeSensor);

  long distance = DistanceCM();

  Serial.print(left_flame);
  Serial.print("\t");
  Serial.print(center_flame);
  Serial.print("\t");
  Serial.print(right_flame);
  Serial.print("\t");
  Serial.println(smoke_status);

  // =====================================
  // Smoke Alert
  // =====================================

  if (smoke_status > 500) {
    Serial.println("ALERT: Smoke Detected!");
  }

  // =====================================
  // Fire detected on Left
  // =====================================

  if (left_flame <= 250) {

    Stop();
    Flooding(true);

    Hose_sweep(Servo_Center, Servo_Min, -3);
    Hose_sweep(Servo_Min, Servo_Center, 3);

    Flooding(false);
  }

  // =====================================
  // Fire detected in Center
  // =====================================

  else if (center_flame <= 350) {

    Stop();
    Flooding(true);

    Hose_sweep(Servo_Center, Servo_Max, 3);
    Hose_sweep(Servo_Max, Servo_Min, -3);
    Hose_sweep(Servo_Min, Servo_Center, 3);

    Flooding(false);
  }

  // =====================================
  // Fire detected on Right
  // =====================================

  else if (right_flame <= 250) {

    Stop();
    Flooding(true);

    Hose_sweep(Servo_Center, Servo_Max, 3);
    Hose_sweep(Servo_Max, Servo_Center, -3);

    Flooding(false);
  }

  // =====================================
  // Flame weak on Left side
  // =====================================

  else if (left_flame >= 251 && left_flame <= 700) {

    Flooding(false);

    Backward();
    if (SmartMove(100)) return;

    Left();
    if (SmartMove(200)) return;
  }

  // =====================================
  // Flame weak in Front
  // =====================================

  else if (center_flame >= 251 && center_flame <= 800) {

    Flooding(false);
    Forward();
  }

  // =====================================
  // Flame weak on Right side
  // =====================================

  else if (right_flame >= 251 && right_flame <= 700) {

    Flooding(false);

    Backward();
    if (SmartMove(100)) return;

    Right();
    if (SmartMove(200)) return;
  }

  // =====================================
  // Patrol Mode
  // =====================================

  else {

    Flooding(false);

    // No obstacle
    if (distance > 25 || distance == 0) {
      Forward();
    }

    // Obstacle detected
    else {

      Stop();
      if (SmartMove(200)) return;

      // Try Right
      Right();
      if (SmartMove(350)) return;

      Stop();
      if (SmartMove(100)) return;

      distance = DistanceCM();

      if (distance > 25 || distance == 0) {

        Forward();
        if (SmartMove(500)) return;

        Left();
        if (SmartMove(350)) return;

        Forward();
      }

      else {

        // Try Left
        Left();
        if (SmartMove(700)) return;

        Stop();
        if (SmartMove(100)) return;

        distance = DistanceCM();

        if (distance > 25 || distance == 0) {

          Forward();
          if (SmartMove(500)) return;

          Right();
          if (SmartMove(350)) return;

          Forward();
        }

        else {

          // Wall Mode
          while (distance < 25 && distance != 0) {

            Left();
            if (SmartMove(250)) return;

            Stop();
            if (SmartMove(100)) return;

            distance = DistanceCM();
          }

          Forward();
        }
      }
    }
  }

  delay(10);
}