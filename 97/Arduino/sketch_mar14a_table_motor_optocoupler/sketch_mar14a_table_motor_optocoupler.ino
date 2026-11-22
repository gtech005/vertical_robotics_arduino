99const int UP_PIN = 8;
const int DOWN_PIN = 10; // Updated for physical spacing

// If you removed the jumper and the desk moves when the pin is LOW, 
// keep these as is. If it moves when HIGH, swap them.
const int PRESS = LOW;  
const int RELEASE = HIGH;

void setup() {
  Serial.begin(9600);
  
  pinMode(UP_PIN, OUTPUT);
  pinMode(DOWN_PIN, OUTPUT);
  
  // Initialize as RELEASED so the desk doesn't move on startup
  digitalWrite(UP_PIN, RELEASE);
  digitalWrite(DOWN_PIN, RELEASE);

  Serial.println("System Ready. Pins 8 (UP) and 10 (DOWN) active.");
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = toupper(Serial.read());

    if (cmd == 'U') {
      digitalWrite(DOWN_PIN, RELEASE); 
      digitalWrite(UP_PIN, PRESS);
      Serial.println("Moving UP...");
    } 
    else if (cmd == 'D') {
      digitalWrite(UP_PIN, RELEASE);  
      digitalWrite(DOWN_PIN, PRESS);
      Serial.println("Moving DOWN...");
    } 
    else if (cmd == 'S') {
      digitalWrite(UP_PIN, RELEASE);
      digitalWrite(DOWN_PIN, RELEASE);
      Serial.println("STOPPED.");
    }
  }
}
