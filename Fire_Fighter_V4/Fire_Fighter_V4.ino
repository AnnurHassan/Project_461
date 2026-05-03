#define enA 3
#define in1 13
#define in2 12
#define in3 11
#define in4 10
#define enB 3

#define ir_R A2   // Right
#define ir_F A1   // Front
#define ir_L A0   // Left
#define smokeSensor A3

#define servoPin 9
#define pump 8

#define trigPin 6
#define echoPin 5

int Speed = 160;
int s1, s2, s3, smoke;
bool fireJustExtinguished = false;

// =====================================
// Motor Functions
// =====================================
void forword() {
  digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);  digitalWrite(in4, HIGH);
}

void backword() {
  digitalWrite(in1, LOW);  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW);
}

void turnRight() {
  digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW);
}

void turnLeft() {
  digitalWrite(in1, LOW);  digitalWrite(in2, HIGH);
  digitalWrite(in3, LOW);  digitalWrite(in4, HIGH);
}

void Stop() {
  digitalWrite(in1, LOW); digitalWrite(in2, LOW);
  digitalWrite(in3, LOW); digitalWrite(in4, LOW);
}

// =====================================
// Servo Pulse
// =====================================
void servoPulse(int pin, int angle) {
  int pwm = (angle * 11) + 500;
  digitalWrite(pin, HIGH);
  delayMicroseconds(pwm);
  digitalWrite(pin, LOW);
  delay(20);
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
  return (duration * 0.034) / 2;
}

// =====================================
// Align and Fight
// =====================================
void AlignAndFight() {
  Stop();
  
  s1 = analogRead(ir_R);
  s2 = analogRead(ir_F);
  s3 = analogRead(ir_L);

  if (s3 < s2 && s3 < s1) {        // Left fire
    turnLeft();
    delay(380);
  } 
  else if (s1 < s2 && s1 < s3) {   // Right fire
    turnRight();
    delay(380);
  }
  Stop();
  delay(300);

  digitalWrite(pump, HIGH);
  
  // Wide sweep
  for (int angle = 60; angle <= 130; angle += 4) servoPulse(servoPin, angle);
  for (int angle = 130; angle >= 50; angle -= 4) servoPulse(servoPin, angle);
  
  digitalWrite(pump, LOW);
  delay(600);
}

// =====================================
// Post Fire Action
// =====================================
void PostFireAction() {
  Serial.println(">>> FIRE EXTINGUISHED - Post Action <<<");
  
  Stop();
  delay(1500);        // Stop for 1.5 seconds
  
  backword();
  delay(700);
  Stop();
  
  turnRight();        // Change to turnLeft() if you prefer
  delay(650);
  Stop();

  fireJustExtinguished = false;
  Serial.println("Resuming Patrol...");
}

// =====================================
// SETUP
// =====================================
void setup() {
  Serial.begin(9600);

  pinMode(ir_R, INPUT);
  pinMode(ir_F, INPUT);
  pinMode(ir_L, INPUT);
  pinMode(smokeSensor, INPUT);
  
  pinMode(enA, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  
  pinMode(servoPin, OUTPUT);
  pinMode(pump, OUTPUT);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  analogWrite(enA, Speed);
  analogWrite(enB, Speed);

  // Initial Servo Test
  for (int angle = 90; angle <= 140; angle += 5) servoPulse(servoPin, angle);
  for (int angle = 140; angle >= 40; angle -= 5) servoPulse(servoPin, angle);
  for (int angle = 40; angle <= 95; angle += 5)  servoPulse(servoPin, angle);

  digitalWrite(pump, LOW);
  Stop();

  Serial.println("Fire Fighting Robot Ready!");
}

// =====================================
// LOOP
// =====================================
void loop() {

  if (fireJustExtinguished) {
    PostFireAction();
    return;
  }

  s1 = analogRead(ir_R);
  s2 = analogRead(ir_F);
  s3 = analogRead(ir_L);
  smoke = analogRead(smokeSensor);

  Serial.print(s1); Serial.print("\t");
  Serial.print(s2); Serial.print("\t");
  Serial.print(s3); Serial.print("\tSmoke: ");
  Serial.print(smoke); Serial.print("\tDist: ");
  Serial.println(DistanceCM());

  // Strong Fire
  if (s1 < 250 || s2 < 350 || s3 < 250) {
    AlignAndFight();
    
    delay(500);
    if (analogRead(ir_F) > 320) {           // Re-check center
      fireJustExtinguished = true;
    }
  }

  // Weak Flame
  else if (s1 >= 251 && s1 <= 700) {
    digitalWrite(pump, LOW);
    backword();
    delay(100);
    turnRight();
    delay(220);
  }
  else if (s2 >= 251 && s2 <= 800) {
    digitalWrite(pump, LOW);
    forword();
  }
  else if (s3 >= 251 && s3 <= 700) {
    digitalWrite(pump, LOW);
    backword();
    delay(100);
    turnLeft();
    delay(220);
  }

  // Patrol
  else {
    digitalWrite(pump, LOW);
    long dist = DistanceCM();
    if (dist > 25) {
      forword();
    } else {
      Stop();
      turnRight();
      delay(400);
    }
  }

  delay(10);
}