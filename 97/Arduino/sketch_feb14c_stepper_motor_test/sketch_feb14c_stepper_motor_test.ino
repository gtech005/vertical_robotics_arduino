#include <AFMotor.h>
// #include <Servo.h>


// 200 steps per revolution for 1.8° Nema 17
AF_Stepper stepmotor(200, 1);   // (steps per revolution, Motor Port 1)

// DC motor on M1
AF_DCMotor motor(3);

// DC hobby servo
// Servo servo1;

int relayPin = 10;
int limitSwitchPin = 7;
bool switch_triggered = false;

void setup() {
  Serial.begin(9600);
  Serial.println("Stepper Test Starting...");
  // servo1.attach(9);
  
  stepmotor.setSpeed(30);   // Set speed to 60 RPM

  // turn on DC motor at port#2
  motor.setSpeed(100);
  motor.run(RELEASE);
  
  // Set pin for relay
  // pinMode(relayPin, OUTPUT);
  
  // Set pin for Limit siwtch
  // pinMode(limitSwitchPin, INPUT_PULLUP);
}

void loop() {

  Serial.println("Forward");
  // motor.step(200, FORWARD, SINGLE);   // One full revolution
  stepmotor.step(10, BACKWARD, MICROSTEP);
  delay(1000);

  Serial.println("Backward");
  stepmotor.step(10, FORWARD, MICROSTEP);  // One full revolution 
  delay(1000);
}
