
// This file is the last successful test on 4 dec, 2026 
const byte STEP_PIN = 2;
const byte DIR_PIN  = 3;
const byte ENA_PIN  = 6;

// Verify enable polarity on your driver
const byte MOTOR_ENABLE  = HIGH;
const byte MOTOR_DISABLE = LOW;

// 1/8 microstepping, 1.8 degree motor
const int STEPS_PER_REV = 1600;
const int PULSE_US = 1000;

void rotateMotor(int steps, bool direction) {

  digitalWrite(DIR_PIN, direction);
  delay(10);

  for (int i = 0; i < steps; i++) {

    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(PULSE_US);

    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(PULSE_US);
  }
}

void setup() {

  // Initialize output states
  digitalWrite(STEP_PIN, HIGH);
  digitalWrite(DIR_PIN, HIGH);
  digitalWrite(ENA_PIN, MOTOR_DISABLE);

  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(ENA_PIN, OUTPUT);

  Serial.begin(9600);

  Serial.println("Stepper motor test");
  Serial.println("T : Rotation test");
  Serial.println("E : Enable motor");
  Serial.println("D : Disable motor");
}

void loop() {

  if (Serial.available()) {

    char command = Serial.read();

    if (command == 'E') {
      digitalWrite(ENA_PIN, MOTOR_ENABLE);
      Serial.println("Motor enable requested");
    }

    else if (command == 'D') {
      digitalWrite(ENA_PIN, MOTOR_DISABLE);
      Serial.println("Motor disable requested");
    }

    else if (command == 'T') {

      digitalWrite(ENA_PIN, MOTOR_ENABLE);
      delay(100);

      Serial.println("Forward");
      rotateMotor(STEPS_PER_REV, HIGH);

      delay(1000);

      Serial.println("Reverse");
      rotateMotor(STEPS_PER_REV, LOW);

      digitalWrite(ENA_PIN, MOTOR_DISABLE);

      Serial.println("Test complete");
    }
  }
}
