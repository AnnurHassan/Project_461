#define M1A 13
#define M1B 12
#define M2A 11
#define M2B 10
#define speed 3



void setup() {
  // put your setup code here, to run once:
  pinMode(M1A, OUTPUT);
  pinMode(M1B, OUTPUT);
  pinMode(M2A, OUTPUT);
  pinMode(M2B, OUTPUT);
  pinMode(speed, OUTPUT);

  analogWrite(speed, 255);
}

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


void loop() {
  // put your main code here, to run repeatedly:
  Forward();
  delay(1000);

  Stop();
  delay(1000);

  Left();
  delay(1000);

  Stop();
  delay(1000);

  Right();
  delay(1000);

  Stop();
  delay(1000);

  Backward();
  delay(1000);

  Stop();
  delay(1000);
}
