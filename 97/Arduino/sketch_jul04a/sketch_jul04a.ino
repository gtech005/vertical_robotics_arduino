#include <AFMotor.h>
#include <Servo.h>

Servo servo1;

// Serial communication related variables
String inputString = "";
bool messageComplete = false;

int val1 = 0;
int val2 = 0;

// Motor related variables
int i = 0;
int motor_switch = 0;

void serail_comm_setup() {
   Serial.begin(9600); // Match baud rate with PC side
  inputString.reserve(50); // reserve space to avoid fragmentation
}

bool serial_communication() {
   // Read incoming serial characters
  while (Serial.available()) {
    char inChar = (char)Serial.read();

    // End of message is marked by '\r'
    if (inChar == '\r') {
      messageComplete = true;
      break;
    } else {
      inputString += inChar;
    }
  }

  // When a complete message is received
  if (messageComplete) {
    // Check if the message starts with 'm '
    if (inputString.startsWith("m ")) {
      // Parse the values
      int firstSpace = inputString.indexOf(' ');
      int secondSpace = inputString.indexOf(' ', firstSpace + 1);

      if (secondSpace > 0) {
        String val1Str = inputString.substring(firstSpace + 1, secondSpace);
        String val2Str = inputString.substring(secondSpace + 1);

        val1 = val1Str.toFloat(); // use .toFloat() if needed
        val2 = val2Str.toFloat();

        // Print the values for debugging
        Serial.print("Received val1: ");
        Serial.print(val1);
        Serial.print(", val2: ");
        Serial.println(val2);
        if (val1Str.toInt() == 0) {
          motor_switch = 0;
        }else {
          motor_switch = 1;
          }
        
      } else {
        Serial.println("Invalid message format.");
      }
    } else {
      Serial.println("Unknown command.");
    }

    // Clear for next message
    inputString = "";
    messageComplete = false;
  } 
}

void setup() {
  // turn on servo
  servo1.attach(9);

  // setup comm
  void serail_comm_setup() {
     Serial.begin(9600); // Match baud rate with PC side
    inputString.reserve(50); // reserve space to avoid fragmentation
  }

}



void command_motors(){
   if (motor_switch) {
    servo1.write(i);
    i++;
    if (i > 254) {
      i = 0;
      } 
  } 
}

void loop() {

  // Serial comm
  // Read incoming serial characters
  serial_communication();

  // Set up motor cmd
  command_motors();
  
 }
  
