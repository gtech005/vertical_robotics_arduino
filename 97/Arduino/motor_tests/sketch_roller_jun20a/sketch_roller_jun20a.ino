#include <AFMotor.h>
#include <Servo.h>

// Connect a stepper motor to motor port #2 (M3 and M4)
AF_Stepper stepperMotor(20, 2);

// DC motor on M1
AF_DCMotor motor(1);

// DC hobby servo
Servo servo1;

int motorSpeed = 50;
uint8_t currentDirection = FORWARD;
bool switchDirection = true;

void setup() {
  // turn on servo
  servo1.attach(9);
}

int i = 0;
dir = 1;
void loop() {
  
  servo1.write(i);
  delay(1);

  if (i <= 0) {
    dir*-1;
  }
  if (i > 254) {
    dir*-1;
    delay(500);
  }
  i = i + (dir);
}
