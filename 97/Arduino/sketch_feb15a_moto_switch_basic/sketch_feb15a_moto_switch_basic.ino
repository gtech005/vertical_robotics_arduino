#include <AFMotor.h>

AF_Stepper stepmotor(200, 1);

int limitSwitchPin = 2;

void setup() {
  Serial.begin(9600);
  stepmotor.setSpeed(30);

  pinMode(limitSwitchPin, INPUT_PULLUP);
}

void loop() {

  if (digitalRead(limitSwitchPin) == LOW) {
    Serial.println("LIMIT TRIGGERED");
    return;
  }

  Serial.println("FORWARD");
  stepmotor.step(10, FORWARD, MICROSTEP);
  delay(1000);

  Serial.println("BACKWARD");
  stepmotor.step(10, BACKWARD, MICROSTEP);
  delay(1000);
}

// THIS TEST WORKED! Limit siwtched Triggered and stepper motor moves (updated 15th Feb, 2026, 17h22)
