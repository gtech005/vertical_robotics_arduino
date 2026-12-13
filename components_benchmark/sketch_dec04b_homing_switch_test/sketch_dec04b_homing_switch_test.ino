
const byte HOME_PIN = 8;

int lastState = -1;

void setup() {
  pinMode(HOME_PIN, INPUT_PULLUP);

  Serial.begin(9600);
  Serial.println("Homing switch test");
}

void loop() {

  int homeState = digitalRead(HOME_PIN);

  if (homeState != lastState) {

    if (homeState == HIGH) {
      Serial.println("HIGH - HOME ACTIVE");
    }
    else {
      Serial.println("LOW - HOME INACTIVE");
    }

    lastState = homeState;
  }

  delay(20);
}
