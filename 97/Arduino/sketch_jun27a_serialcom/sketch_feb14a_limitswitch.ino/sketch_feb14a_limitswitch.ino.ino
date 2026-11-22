// Set pin for for the limit switch. In our case, it is attached to the pin number 7 on the arduino 
int limitSwitchPin = 7;
int pinVal = 0;

void setup() {
  // put your setup code here, to run once:
  pinMode(limitSwitchPin, INPUT_PULLUP);
  Serial.begin(9600);

}

void loop() {
  // put your main code here, to run repeatedly:
  pinVal = digitalRead(limitSwitchPin);
  if (pinVal == LOW) {
    Serial.println("Limit switch triggered!");
    delay(20);
    if (digitalRead(limitSwitchPin) == LOW) {
      Serial.println("Confrimed Limit switch triggered!");
    }
  } else {
    Serial.println("Limit switch NOT triggered!");
   }

  delay(2000);

}
