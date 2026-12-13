
#include <Arduino.h>

const byte STEP_PIN = 2;
const byte DIR_PIN = 3;
const byte ENA_PIN = 6;
const byte HOME_PIN = 8;

const byte ROLLER_PWM = 5;
const byte ROLLER_IN1 = 4;
const byte ROLLER_IN2 = A5;
const byte RELAY_PIN = 7;

const long STEPS_PER_REV = 1600;
const unsigned long STEP_INTERVAL = 4000;

long remainingSteps = 0;
unsigned long lastStep = 0;

bool enabled = false;

void stopMotion() {
  remainingSteps = 0;
  digitalWrite(STEP_PIN, HIGH);
}

void startMotion(byte direction, long steps) {
  if (!enabled) {
    Serial.println(F("ERR DRIVER_DISABLED"));
    return;
  }

  if (remainingSteps > 0) {
    Serial.println(F("ERR BUSY"));
    return;
  }

  if (digitalRead(HOME_PIN) == LOW) {
    Serial.println(F("ERR SWITCH_PRESSED"));
    return;
  }

  digitalWrite(DIR_PIN, direction);
  lastStep = micros();
  remainingSteps = steps;

  Serial.print(F("DIR="));
  Serial.print(direction);
  Serial.print(F(" STEPS="));
  Serial.println(steps);
}

void setup() {
  digitalWrite(STEP_PIN, HIGH);
  digitalWrite(ENA_PIN, LOW);
  digitalWrite(DIR_PIN, LOW);

  digitalWrite(ROLLER_PWM, LOW);
  digitalWrite(ROLLER_IN1, LOW);
  digitalWrite(ROLLER_IN2, LOW);
  digitalWrite(RELAY_PIN, LOW);

  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(ENA_PIN, OUTPUT);
  pinMode(HOME_PIN, INPUT_PULLUP);

  pinMode(ROLLER_PWM, OUTPUT);
  pinMode(ROLLER_IN1, OUTPUT);
  pinMode(ROLLER_IN2, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  Serial.begin(115200);

  Serial.println(F("SLIDER CALIBRATION"));
  Serial.println(F("E: Enable"));
  Serial.println(F("D: Disable"));
  Serial.println(F("F: DIR HIGH, 1600 steps"));
  Serial.println(F("R: DIR LOW, 1600 steps"));
  Serial.println(F("J: DIR HIGH, 100 steps"));
  Serial.println(F("K: DIR LOW, 100 steps"));
  Serial.println(F("S: Stop"));
  Serial.println(F("P: Switch status"));
}

void loop() {

  if (Serial.available()) {
    char cmd = Serial.read();

    switch (cmd) {

      case 'E':
        digitalWrite(ENA_PIN, HIGH);
        enabled = true;
        Serial.println(F("ENABLED"));
        break;

      case 'D':
        stopMotion();
        digitalWrite(ENA_PIN, LOW);
        enabled = false;
        Serial.println(F("DISABLED"));
        break;

      case 'F':
        startMotion(HIGH, 10L*STEPS_PER_REV);
        break;

      case 'R':
        startMotion(LOW, 10L*STEPS_PER_REV);
        break;

      case 'J':
        startMotion(HIGH, 100);
        break;

      case 'K':
        startMotion(LOW, 100);
        break;

      case 'S':
        stopMotion();
        Serial.println(F("STOPPED"));
        break;

      case 'P':
        Serial.print(F("HOME SWITCH: "));
        Serial.println(
          digitalRead(HOME_PIN) == LOW
          ? F("PRESSED")
          : F("RELEASED")
        );
        break;
    }
  }

  if (remainingSteps > 0) {

    if (digitalRead(HOME_PIN) == LOW) {
      stopMotion();
      Serial.println(F("STOP LIMIT SWITCH"));
      return;
    }

    unsigned long now = micros();

    if (now - lastStep >= STEP_INTERVAL) {
      lastStep = now;

      digitalWrite(STEP_PIN, LOW);
      delayMicroseconds(20);
      digitalWrite(STEP_PIN, HIGH);

      remainingSteps--;

      if (remainingSteps == 0) {
        Serial.println(F("MOVEMENT COMPLETE"));
      }
    }
  }
}
