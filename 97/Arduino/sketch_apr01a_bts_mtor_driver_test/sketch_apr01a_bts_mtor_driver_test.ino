// Motor control pins
const int RPWM = 5;
const int LPWM = 6;
const int REN  = 7;
const int LEN  = 8;

// Hall sensor
const int hallPin = 2;
volatile long position = 0;

// Target position
long target = 2000;

void setup() {
  pinMode(RPWM, OUTPUT);
  pinMode(LPWM, OUTPUT);
  pinMode(REN, OUTPUT);
  pinMode(LEN, OUTPUT);

  pinMode(hallPin, INPUT);

  attachInterrupt(digitalPinToInterrupt(hallPin), countPulse, RISING);

  digitalWrite(REN, HIGH);
  digitalWrite(LEN, HIGH);

  Serial.begin(9600);
}

void loop() {
  Serial.println(position);

  if (position < target) {
    moveUp();
  } else {
    //stopMotor();
    moveDown();
  }

  if (position > 2*target) {
    position = 0;
  }
  
  position++;
  delay(10);
  
}

void moveUp() {
  analogWrite(RPWM, 200);  // speed
  analogWrite(LPWM, 0);
}

void moveDown() {
  analogWrite(RPWM, 0);
  analogWrite(LPWM, 200);
}

void stopMotor() {
  analogWrite(RPWM, 0);
  analogWrite(LPWM, 0);
}

void countPulse() {
  position++;
}







//#define RPWM 5
//#define LPWM 6
//
//bool dir = true;
//
//
//void setup() {
//  pinMode(RPWM, OUTPUT);
//  pinMode(LPWM, OUTPUT);
//  analogWrite(RPWM, 0);
//  analogWrite(LPWM, 0);
//
//}
//
//void loop() {
//  // put your main code here, to run repeatedly:
//  if (dir) {
//    analogWrite(RPWM, 10);
//    analogWrite(LPWM, 0);
//  } else {
//    analogWrite(RPWM, 0);
//    analogWrite(LPWM, 20);
//  }
//  
//}
