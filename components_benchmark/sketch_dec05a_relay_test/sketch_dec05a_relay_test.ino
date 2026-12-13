
const byte RELAY_PIN = 7;

void setup() {

  digitalWrite(RELAY_PIN, LOW);
  pinMode(RELAY_PIN, OUTPUT);

  Serial.begin(9600);

  Serial.println("Relay module test");
  Serial.println("H : Set D7 HIGH");
  Serial.println("L : Set D7 LOW");
  Serial.println("T : Automatic switching test");
}

void loop() {

  if (Serial.available()) {

    char command = Serial.read();

    switch (command) {
<
      case 'H':
        digitalWrite(RELAY_PIN, HIGH);
        Serial.println("D7 = HIGH");
        break;

      case 'L':
        digitalWrite(RELAY_PIN, LOW);
        Serial.println("D7 = LOW");
        break;

      case 'T':

        Serial.println("Automatic relay test");

        for (int i = 0; i < 3; i++) {

          digitalWrite(RELAY_PIN, HIGH);
          Serial.println("D7 = HIGH");
          delay(2000);

          digitalWrite(RELAY_PIN, LOW);
          Serial.println("D7 = LOW");
          delay(2000);
        }

        Serial.println("Test complete");
        break;
    }
  }
}
