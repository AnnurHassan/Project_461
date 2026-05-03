#include <Servo.h>

// =====================================
// Pin Definitions
// =====================================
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

// =====================================
// Configuration & Thresholds (Easy to tune)
// =====================================
#define Servo_Center 90
#define Servo_Min    55
#define Servo_Max    125

const int FLAME_STRONG_LR = 250;
const int FLAME_STRONG_C  = 350;
const int FLAME_WEAK_LR   = 700;
const int FLAME_WEAK_C    = 800;
const int SMOKE_THRESHOLD = 500;

const int NORMAL_SPEED = 160;
const int TURN_SPEED   = 250;

const unsigned long MOVE_CHUNK = 20;   // ms per check

// =====================================
// Objects
// =====================================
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

void SetSpeed(int speed) {
  analogWrite(MotorSpeed, speed);
}

// =====================================
// Pump Functions
// =====================================
void Flooding(bool status) {
  digitalWrite(relayPin, status ? LOW : HIGH);   // Active LOW relay assumed
}

// =====================================
// Servo Sweep
// =====================================
void Hose_sweep(int startAngle, int endAngle, int stepValue) {
  if (stepValue > 0) {
    for (int angle = startAngle; angle <= endAngle; angle += stepValue) {
      Fire_Hose.write(angle);
      delay(15);
    }
  } else {
    for (int angle = startAngle; angle >= endAngle; angle += stepValue) {
      Fire_Hose.write(angle);
      delay(15);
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
  return (distance == 0) ? 999 : distance;   // 999 = no obstacle / timeout
}

// =====================================
// Flame Detection
// =====================================
bool FireDetected() {
  if (analogRead(flameL) <= FLAME_STRONG_LR) return true;
  if (analogRead(flameC) <= FLAME_STRONG_C)  return true;
  if (analogRead(flameR) <= FLAME_STRONG_LR) return true;
  return false;
}

// =====================================
// Smart Movement with Fire Check
// Returns true if fire detected during movement
// =====================================
bool SmartMove(unsigned long moveTime, int speed = NORMAL_SPEED) {
  unsigned long startTime = millis();
  SetSpeed(speed);

  while (millis() - startTime < moveTime) {
    delay(MOVE_CHUNK);

    if (FireDetected()) {
      Stop();
      return true;
    }
  }
  return false;
}

// =====================================
// Fire Fighting Functions
// =====================================
void FightLeft() {
  Stop();
  long dist = DistanceCM();
  if (dist < 20) {
    Backward();
    delay(400);
    Stop();
  }

  Flooding(true);
  Hose_sweep(Servo_Center, Servo_Min, 4);
  Hose_sweep(Servo_Min, Servo_Center, -4);
  Flooding(false);
}

void FightCenter() {
  Stop();
  Flooding(true);
  Hose_sweep(Servo_Center, Servo_Max, 4);
  Hose_sweep(Servo_Max, Servo_Min, -4);
  Hose_sweep(Servo_Min, Servo_Center, 4);
  Flooding(false);
}

void FightRight() {
  Stop();
  long dist = DistanceCM();
  if (dist < 20) {
    Backward();
    delay(400);
    Stop();
  }

  Flooding(true);
  Hose_sweep(Servo_Center, Servo_Max, 4);
  Hose_sweep(Servo_Max, Servo_Center, -4);
  Flooding(false);
}

// =====================================
// Setup
// =====================================
void setup() {
  Serial.begin(9600);

  // Motor pins
  pinMode(M1A, OUTPUT);
  pinMode(M1B, OUTPUT);
  pinMode(M2A, OUTPUT);
  pinMode(M2B, OUTPUT);
  pinMode(MotorSpeed, OUTPUT);

  // Other pins
  pinMode(relayPin, OUTPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  // Sensors
  pinMode(flameL, INPUT);
  pinMode(flameC, INPUT);
  pinMode(flameR, INPUT);
  pinMode(smokeSensor, INPUT);

  SetSpeed(NORMAL_SPEED);
  Flooding(false);
  Stop();

  Fire_Hose.attach(servoPin);
  Fire_Hose.write(Servo_Center);

  Serial.println("Fire Fighting Robot Ready!");
}

// =====================================
// Main Loop
// =====================================
void loop() {
  // Read all sensors
  int left_flame   = analogRead(flameL);
  int center_flame = analogRead(flameC);
  int right_flame  = analogRead(flameR);
  int smoke        = analogRead(smokeSensor);
  long distance    = DistanceCM();

  // Debug output
  Serial.print(left_flame);
  Serial.print("\t");
  Serial.print(center_flame);
  Serial.print("\t");
  Serial.print(right_flame);
  Serial.print("\t");
  Serial.print(smoke);
  Serial.print("\tDist: ");
  Serial.println(distance);

  // Smoke Alert
  if (smoke > SMOKE_THRESHOLD) {
    Serial.println(">>> SMOKE DETECTED! <<<");
    // Optional: You can make robot search more aggressively here
  }

  // =====================================
  // 1. Strong Fire Detection (Highest Priority)
  // =====================================
  if (left_flame <= FLAME_STRONG_LR) {
    FightLeft();
  }
  else if (center_flame <= FLAME_STRONG_C) {
    FightCenter();
  }
  else if (right_flame <= FLAME_STRONG_LR) {
    FightRight();
  }

  // =====================================
  // 2. Weak Flame - Approach
  // =====================================
  else if (left_flame <= FLAME_WEAK_LR) {
    Flooding(false);
    Backward();
    if (SmartMove(150)) goto next_loop;   // Fire found during move

    Left();
    if (SmartMove(300, TURN_SPEED)) goto next_loop;
  }

  else if (center_flame <= FLAME_WEAK_C) {
    Flooding(false);
    Forward();
    if (SmartMove(200)) goto next_loop;
  }

  else if (right_flame <= FLAME_WEAK_LR) {
    Flooding(false);
    Backward();
    if (SmartMove(150)) goto next_loop;

    Right();
    if (SmartMove(300, TURN_SPEED)) goto next_loop;
  }

  // =====================================
  // 3. Patrol + Obstacle Avoidance
  // =====================================
  else {
    Flooding(false);

    if (distance > 25) {
      Forward();
    } 
    else {
      // Obstacle avoidance routine
      Stop();
      if (SmartMove(300)) goto next_loop;

      // Try Right first
      Right();
      if (SmartMove(450, TURN_SPEED)) goto next_loop;
      Stop();

      distance = DistanceCM();
      if (distance > 25) {
        Forward();
        if (SmartMove(600)) goto next_loop;
        Left();
        if (SmartMove(400, TURN_SPEED)) goto next_loop;
      } 
      else {
        // Try Left
        Left();
        if (SmartMove(700, TURN_SPEED)) goto next_loop;
        Stop();

        distance = DistanceCM();
        if (distance > 25) {
          Forward();
          if (SmartMove(600)) goto next_loop;
          Right();
          if (SmartMove(400, TURN_SPEED)) goto next_loop;
        } 
        else {
          // Wall following (keep turning left until open)
          while (DistanceCM() < 25) {
            Left();
            if (SmartMove(300, TURN_SPEED)) goto next_loop;
            Stop();
            delay(100);
          }
        }
      }
    }
  }

next_loop:
  delay(10);
}