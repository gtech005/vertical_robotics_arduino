
// The Last successful test on DC motor using buck converter and L298

const byte ENA_PIN = 5;
const byte IN1_PIN = 4;
const byte IN2_PIN = A5;

int motorSpeed = 128;  // 50% PWM

bool motorRunning = false;
unsigned long startTime = 0;

const unsigned long TEST_DURATION = 3000;

void stopMotor() {
  analogWrite(ENA_PIN, 0);

  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, LOW);

  motorRunning = false;

  Serial.println("Motor stopped");
}

void runMotor(bool forward) {

  // Disable output before setting direction
  analogWrite(ENA_PIN, 0);

  digitalWrite(IN1_PIN, forward ? HIGH : LOW);
  digitalWrite(IN2_PIN, forward ? LOW : HIGH);

  analogWrite(ENA_PIN, motorSpeed);

  startTime = millis();
  motorRunning = true;

  Serial.print(forward ? "Forward" : "Reverse");
  Serial.print(" | PWM: ");
  Serial.println(motorSpeed);
}

void setup() {

  digitalWrite(ENA_PIN, LOW);
  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, LOW);

  pinMode(ENA_PIN, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);

  Serial.begin(9600);

  stopMotor();

  Serial.println("DC motor test");
  Serial.println("F : Forward");
  Serial.println("R : Reverse");
  Serial.println("S : Stop");
  Serial.println("1 : 25% speed");
  Serial.println("2 : 50% speed");
  Serial.println("3 : 75% speed");
  Serial.println("4 : 100% speed");
}

void loop() {

  if (Serial.available()) {

    char command = Serial.read();

    switch (command) {

      case 'F':
        if (!motorRunning) {
          runMotor(true);
        }
        break;

      case 'R':
        if (!motorRunning) {
          runMotor(false);
        }
        break;

      case 'S':
        stopMotor();
        break;

      case '1':
        motorSpeed = 64;
        break;

      case '2':
        motorSpeed = 128;
        break;

      case '3':
        motorSpeed = 192;
        break;

      case '4':
        motorSpeed = 255;
        break;
    }

    if (command >= '1' && command <= '4') {
      if (motorRunning) {
        analogWrite(ENA_PIN, motorSpeed);
      }

      Serial.print("PWM set to: ");
      Serial.println(motorSpeed);
    }
  }

  // Automatic stop after 3 seconds
  if (motorRunning &&
      millis() - startTime >= TEST_DURATION) {

    stopMotor();
  }
}
