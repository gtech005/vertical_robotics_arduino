#include <AFMotor.h>
#include <Servo.h>

// Connect a stepper motor to motor port#1 (port#1 (M1 and M2), port#2 (M3 and M4) )
AF_Stepper stepperMotor(200, 1);

// DC motor on M1
AF_DCMotor motor(3);

// DC hobby servo
Servo servo1;

// Set pin for power DC relay pin 10 (It is impoprtant to choose this pin as it is only available digital pin on motor shield).
// Also note that this pin is connected to servo 2 on the momtor shield so 2nd servo motor cannot be used anymore.
int relayPin = 10;

// Digital Input Pin to read the limit switch. It is setup on io pin number 7
int limitSwitchPin = 2;
bool switch_triggered = false;

// Roller motor realted varaibles
int motorSpeed = 100;
uint8_t current_direction = FORWARD;
bool start_blade = false;

void setup() {
  // Set Serial comm
  Serial.begin(9600);
  
  // turn on servo
  servo1.attach(9);

  // turn on stepper motor #2
  stepperMotor.setSpeed(30);  // set speed to 60 RPM

  // turn on motor #2
  motor.setSpeed(motorSpeed);
  motor.run(RELEASE);

  // Set pin for relay
  pinMode(relayPin, OUTPUT);
  
  // Set pin for Limit siwtch
  pinMode(limitSwitchPin, INPUT_PULLUP);
}

bool homing_reached = false;
bool max_extension_reached = false;
int stepper_linear_position = 0;
int stepper_max_position = 100;

int motor_blade_counter = 0;
int motor_blade_max_counter = 100;

void start_blade()
{
  motor.run(current_direction);
  digitalWrite(relayPin, HIGH);
}

void close_blade()
{
  motor.run(RELEASE);
  digitalWrite(relayPin, LOW);
}

void loop() {
  // Serial communication to get roller motor commands

  // Search HOMING position for the slider, i.e. when the limitSwitch triggered
  int pinVal = digitalRead(limitSwitchPin);
  if (pinVal == LOW) {
    Serial.println("Limit switch triggered!");
    delay(20);
    if (digitalRead(limitSwitchPin) == LOW) {
      Serial.println("Confrimed Limit switch triggered!");
      switch_triggered = true;
      homing_reached = true;
    }
  } else {
    Serial.println("Limit switch NOT triggered!");
  }

  Serial.println("Stepper motor Loop!");
  Serial.println(homing_reached);
  Serial.println(max_extension_reached);
  
  // Move the slider backward untill finds the homing position
  if ((!homing_reached) && (!max_extension_reached)) {
    stepperMotor.step(40, BACKWARD, MICROSTEP);
    Serial.println("Stepper motor microstepping!");
    // delay(100);
  }

  // Once the HOMING position found, move the slider forward (to the other end of the HOMING)
  // Stop the slider when reached the Max extension position: MAX_REACH
  if (homing_reached) {
    Serial.println("Stepper motor HOMING REACHED TRUE!");
    Serial.println(stepper_linear_position); Serial.println(stepper_linear_position);
    // Run the stepper forward 
    if (stepper_linear_position < stepper_max_position){
        stepperMotor.step(50, FORWARD, MICROSTEP);
        stepper_linear_position++;      
    } else {
       // Stop the stepper motor (slider), set the homing position to false and start the DC roller motor
       Serial.println("Stepper motor MAX REACHED!");
       delay (5000);
       max_extension_reached = true;
       start_blade = true;
       homing_reached = false;   
    } 
  }
  
  Serial.println("Stepper motor Loop before blade!");
  Serial.println(start_blade);
  Serial.println(max_extension_reached);
  
  if (max_extension_reached) {
    if (start_blade) {
      // Start roller Motor and blade
      Serial.println("Stepper motor START BLADE!");
      Serial.println(motor_blade_counter);
//      motor.run(current_direction);
//      digitalWrite(relayPin, HIGH);

      start_blade();
      
      if (motor_blade_counter >= motor_blade_max_counter) {
        start_blade = false;
        stop_blade();
      }
    }
    

    if (motor_blade_counter >= motor_blade_max_counter + 100) {
      Serial.println("Stepper motor Loop before balde!");
      Serial.println(motor_blade_counter);
      max_extension_reached = false;
      motor_blade_counter = 0;
      stepper_linear_position = 0;
      homing_reached = false;
    }
    motor_blade_counter++;
    
  }
}
