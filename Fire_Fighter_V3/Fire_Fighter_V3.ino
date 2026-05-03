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
// Configuration
// =====================================
#define Servo_Center 90
#define Servo_Min    55
#define Servo_Max    125

const int FLAME_STRONG_LR = 240;
const int FLAME_STRONG_C  = 330;
const int FLAME_WEAK_LR   = 680;
const int FLAME_WEAK_C    = 780;
const int SMOKE_THRESHOLD = 500;

const int NORMAL_SPEED = 180;
const int TURN_SPEED   = 220;

Servo Fire_Hose;
bool fireJustExtinguished = false;   // Changed to temporary flag

// =====================================
// Basic Movement
// =====================================
void Forward()  { digitalWrite(M1A, LOW);  digitalWrite(M1B, HIGH); digitalWrite(M2A, HIGH); digitalWrite(M2B, LOW); }
void Backward() { digitalWrite(M1A, HIGH); digitalWrite(M1B, LOW);  digitalWrite(M2A, LOW);  digitalWrite(M2B, HIGH); }
void Right()    { digitalWrite(M1A, LOW);  digitalWrite(M1B, HIGH); digitalWrite(M2A, LOW);  digitalWrite(M2B, HIGH); }
void Left()     { digitalWrite(M1A, HIGH); digitalWrite(M1B, LOW);  digitalWrite(M2A, HIGH); digitalWrite(M2B, LOW); }
void Stop()     { digitalWrite(M1A, LOW); digitalWrite(M1B, LOW);   digitalWrite(M2A, LOW);  digitalWrite(M2B, LOW); }

void SetSpeed(int speed) {
  analogWrite(MotorSpeed, speed);
}

void Flooding(bool status) {
  digitalWrite(relayPin, status ? LOW : HIGH);
}

void Hose_sweep(int startAngle, int endAngle, int stepValue) {
  if (stepValue > 0) {
    for (int angle = startAngle; angle <= endAngle; angle += stepValue) { Fire_Hose.write(angle); delay(15); }
  } else {
    for (int angle = startAngle; angle >= endAngle; angle += stepValue) { Fire_Hose.write(angle); delay(15); }
  }
}

long DistanceCM() {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000);
  long distance = duration * 0.034 / 2;
  return (distance == 0) ? 999 : distance;
}

// =====================================
// Smart Move
// =====================================
bool SmartMove(unsigned long moveTime, int speed = NORMAL_SPEED) {
  unsigned long start = millis();
  SetSpeed(speed);
  while (millis() - start < moveTime) {
    delay(20);
    if (analogRead(flameC) <= FLAME_STRONG_C) {
      Stop();
      return true;
    }
  }
  return false;
}

// =====================================
// Align & Fight Fire
// =====================================
void AlignAndFight() {
  Stop();
  
  int left   = analogRead(flameL);
  int center = analogRead(flameC);
  int right  = analogRead(flameR);

  if (left < center && left < right) {
    Left();  SmartMove(420, TURN_SPEED);
  } 
  else if (right < center && right < left) {
    Right(); SmartMove(420, TURN_SPEED);
  }

  Stop();
  delay(300);

  long dist = DistanceCM();
  if (dist < 25) { Backward(); delay(300); Stop(); }

  Flooding(true);
  Hose_sweep(Servo_Center - 25, Servo_Center + 35, 5);
  Hose_sweep(Servo_Center + 35, Servo_Center - 25, -5);
  Flooding(false);

  delay(800);
}

// =====================================
// Post Fire Action - New Behavior
// =====================================
void PostFireAction() {
  Serial.println(">>> FIRE EXTINGUISHED - Performing Post Action <<<");
  
  Stop();
  delay(2000);           // Stop for 2 seconds

  Backward();            // Go backward
  delay(800);
  Stop();

  Right();               // Turn (you can change to Left if you prefer)
  delay(600);
  Stop();

  fireJustExtinguished = false;   // Reset flag and resume patrol
  Serial.println("Resuming Patrol Mode...");
}

// =====================================
// SETUP
// =====================================
void setup() {
  Serial.begin(9600);

  pinMode(M1A, OUTPUT); pinMode(M1B, OUTPUT);
  pinMode(M2A, OUTPUT); pinMode(M2B, OUTPUT);
  pinMode(MotorSpeed, OUTPUT);
  pinMode(relayPin, OUTPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  SetSpeed(NORMAL_SPEED);
  Flooding(false);
  Stop();

  Fire_Hose.attach(servoPin);
  Fire_Hose.write(Servo_Center);

  Serial.println("=== Fire Fighting Robot Ready ===");
}

// =====================================
// MAIN LOOP
// =====================================
void loop() {
  
  if (fireJustExtinguished) {
    PostFireAction();
    return;
  }

  int left   = analogRead(flameL);
  int center = analogRead(flameC);
  int right  = analogRead(flameR);
  int smoke  = analogRead(smokeSensor);
  long dist  = DistanceCM();

  Serial.print(left); Serial.print("\t");
  Serial.print(center); Serial.print("\t");
  Serial.print(right); Serial.print("\tSmoke:");
  Serial.print(smoke); Serial.print("\tDist:");
  Serial.println(dist);

  // Strong Fire
  if (left <= FLAME_STRONG_LR || center <= FLAME_STRONG_C || right <= FLAME_STRONG_LR) {
    AlignAndFight();
    
    delay(600);
    if (analogRead(flameC) > FLAME_STRONG_C - 50) {
      fireJustExtinguished = true;
    }
  }

  // Weak Flame
  else if (left <= FLAME_WEAK_LR) {
    Flooding(false);
    Backward(); if (SmartMove(180)) return;
    Left();     if (SmartMove(380, TURN_SPEED)) return;
  }
  else if (center <= FLAME_WEAK_C) {
    Flooding(false);
    Forward(); if (SmartMove(280)) return;
  }
  else if (right <= FLAME_WEAK_LR) {
    Flooding(false);
    Backward(); if (SmartMove(180)) return;
    Right();    if (SmartMove(380, TURN_SPEED)) return;
  }

  // Patrol Mode
  else {
    Flooding(false);
    if (dist > 25) {
      Forward();
    } else {
      Stop();
      if (SmartMove(350)) return;
      Right();
      if (SmartMove(550, TURN_SPEED)) return;
    }
  }

  delay(10);
}