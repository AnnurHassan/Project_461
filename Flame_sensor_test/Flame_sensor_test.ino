#define flame1 A0
#define flame2 A1
#define flame3 A2

void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);

  pinMode(flame1, INPUT);
  pinMode(flame2, INPUT);
  pinMode(flame3, INPUT);

}

int flame1_read() {

    return analogRead(flame1);
}

int flame2_read() {

    return analogRead(flame2);
}

int flame3_read() {

    return analogRead(flame3);
}

void loop() {
  // put your main code here, to run repeatedly:
  Serial.print("Left Sensor : ");
  Serial.print(flame1_read());
  Serial.print(", Center Sensor : ");
  Serial.print(flame2_read());
  Serial.print(", Right Sensor : ");
  Serial.println(flame3_read());
  delay(100);


}
