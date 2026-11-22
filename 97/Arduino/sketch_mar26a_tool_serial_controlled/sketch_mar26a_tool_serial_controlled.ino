//
#include <AFMotor.h>
#include <Servo.h>

// Horizontal sliding motor: Connect Stepper motor (Nema17 Stepper motor) on port#1 of the motor shield ((port#1 (M1 and M2), port#2 (M3 and M4) ))
AF_Stepper stepperMotor(200, 1);
bool slide_forward = false;
bool slide_backward = false;
bool MIN_EXTENSION_REACHED = false;
bool MAX_EXTENSION_REACHED = false;
bool search_home = false;
bool search_max_extension = false;
#define MAX_POSITION_MM 100
int linear_position = 0;
int max_linear_position = 30;

// Rolling brushmotor: A DC motor on M4
AF_DCMotor rollingMotor(4);
int rolling_motor_speed = 100;
uint8_t current_direction = FORWARD;

// Blade motor: It is connected to a servo pin to send digital signal to a relay pin which will activate the blade motor
// Set pin for power DC relay to pin 10 (It is impoprtant to choose this pin as it is only available digital pin on motor shield).
// Also note that this pin is connected to servo 2 on the momtor shield so 2nd servo motor cannot be used anymore.
Servo servo1;
int relayPin = 10;
// Note:- Roller brush motor and blade motor can be controlled (ON or OFF) together
bool start_roller_n_blade = false;
bool roller_blade_state = false;

// Vertical  axis motor: DC motor on M4 for vertical axis motor
AF_DCMotor verticalMotor(4);
int vertical_motor_speed = 100;
bool move_up = false;
bool move_down = false;
bool MIN_HEIGHT_REACHED = false;
bool MAX_HEIGHT_REACHED = false;


// Limit Switch: Digital Input Pin to read the limit switch. It is setup on io pin number 2
int limitSwitchPin = 2;
bool switch_triggered = false;


// Setup Horizontal sliding motor
void set_sliding_motor() {
  stepperMotor.setSpeed(30);  // set speed to 60 RPM 
}

// Setup Roller motor
void set_rolling_brush_motor() {
  rollingMotor.setSpeed(rolling_motor_speed);
  rollingMotor.run(RELEASE);
  
}

// Setup Blade motor
void set_blade_motor() {
  // Set on servo to connect to the realy Pin
  servo1.attach(9); 
}

// Setup Vertical axis  motor
void set_vertical_motor() {
  // turn on rolling motor
  verticalMotor.setSpeed(vertical_motor_speed);slider_switch
  verticalMotor.run(RELEASE);
  
}


void start_roller_blade()
{
  if (MAX_EXTENSION_REACHED) {
    rollingMotor.run(current_direction);
    digitalWrite(relayPin, HIGH);
    roller_blade_state = true;
  } else {
    Serial.println("Cannot start blade motors, Maximum extension not reached!");
  }
}

void stop_roller_blade()
{
  rollingMotor.run(RELEASE);
  digitalWrite(relayPin, LOW);
  roller_blade_state = false;
}

// For the test without connecting to the real switch, just count down and set the pinval to low, TO be removed with real switch
int dummy_switch_counter = 20;
void search_homing_position() {
  // Search HOMING position for the slider, i.e. when the limitSwitch triggered
  int pinVal = digitalRead(limitSwitchPin);
//  int pinVal = HIGH;
//  if (dummy_switch_counter > 0) {// TO be revmoe
//    // dummy_switch_counter--;
//    pinVal = HIGH;
//    Serial.println(dummy_switch_counter);
//  } else {
//    pinVal = LOW;
//  }
  
  if (pinVal == LOW) {
    Serial.println("Limit switch triggered!");
    delay(20);
    if (digitalRead(limitSwitchPin) == LOW) {
      Serial.println("confirmed Limit switch triggered!");
      Serial.println(" HOMING Reached!");
      switch_triggered = true;
      MIN_EXTENSION_REACHED = true;
      search_home = false;
      linear_position = 0;
    }
  } else {
    Serial.println("Limit switch NOT triggered, moving backward...");
    Serial.println(linear_position);
    stepperMotor.step(50, BACKWARD, MICROSTEP);
    linear_position--;
    MAX_EXTENSION_REACHED = false;
    dummy_switch_counter--;
  }
}

void go_max_extension() {
  if (!MAX_EXTENSION_REACHED) {
    stepperMotor.step(50, FORWARD, MICROSTEP);
    Serial.println(linear_position);
    linear_position++;
    
    MIN_EXTENSION_REACHED = false;
    dummy_switch_counter = 20;
  }
}

// Set watch dog timer for safety
#define WATCHDOG_TIMEOUT 3000  // ms (3 seconds)
unsigned long last_com_time = 0;

void check_watchdog() {
  // For the current implementationm wathc dog is to switch off the blade motor if there is no continuous serial cmd to run the blade motor
  if (roller_blade_state) {
    if (millis() - last_com_time > WATCHDOG_TIMEOUT) {
      Serial.println("Watchdog timeout → Motor OFF");
      stop_roller_blade();
    }
  }
}

void setup() {
  // Set Serial comm
  Serial.begin(9600);

  // setup All motors
  set_sliding_motor();
  set_rolling_brush_motor();
  set_blade_motor();
  set_vertical_motor;

  // Setup Pinfs for relay and limit switch
  // Set pin for relay
  pinMode(relayPin, OUTPUT);
  
  // Set pin for Limit siwtch
  pinMode(limitSwitchPin, INPUT_PULLUP);
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = toupper(Serial.read());
    
    // Stop all motors
    if (cmd == 'S') {
      stop_roller_blade();
      verticalMotor.run(RELEASE);
      slide_forward = false;
      slide_backward = false;
      search_home = false;
      search_max_extension = false;
      
      Serial.println("All motors stopped!"); 
    }

    // Search for Homing position
    if (cmd == 'H') {
      Serial.println("Moving BACK...");
      search_home = true;
      search_max_extension = false;
    }
    
    // Search for max extension
    if (cmd == 'E') {
      Serial.println("Going to Max extension ...");
      search_home = false;
      search_max_extension = true; 
    }

    // Cmd to start the blade
    if (cmd == 'B') {
      last_com_time = millis();  // refresh watchdog
      start_roller_blade();
    }
    // Cmd to stop the blade and check for the continuous cmd for the blade
    if (cmd == 'X') {
      stop_roller_blade();
    }
  }

  // Loop for searching home
  if (search_home) {
    search_homing_position();
  }

  // Go max extention
  if (search_max_extension) {
    if (linear_position >= max_linear_position) {
      MAX_EXTENSION_REACHED = true;
      Serial.println(" Max extension Reached!");
      search_max_extension = false;
      
    }
    go_max_extension();
  }

  // Watch dog timer
  check_watchdog();
  
}
