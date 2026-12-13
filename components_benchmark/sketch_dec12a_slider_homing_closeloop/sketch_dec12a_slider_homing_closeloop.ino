
#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

// =========================================
// SLIDER CONTROLLER V2.0
// Serial: 9600 baud, Newline
// =========================================

// Pin configuration
const byte STEP_PIN = 2;
const byte DIR_PIN  = 3;
const byte ENA_PIN  = 6;
const byte HOME_PIN = 8;

// Other tool outputs: keep OFF
const byte ROLLER_PWM = 5;
const byte ROLLER_IN1 = 4;
const byte ROLLER_IN2 = A5;
const byte RELAY_PIN  = 7;

// Motor configuration
const byte HOME_DIR = LOW;
const byte AWAY_DIR = HIGH;

const byte ENABLE_DRIVER  = HIGH;
const byte DISABLE_DRIVER = LOW;

// Mechanical configuration
const float SCREW_LEAD = 8.0; // Provisional
const long PULSES_PER_REV = 1600;

const float PULSES_PER_MM =
    PULSES_PER_REV / SCREW_LEAD;

// Restricted bench-test distances
const float MAX_POSITION_MM = 20.0;
const float HOME_SEARCH_MM  = 30.0;
const float BACKOFF_MM      = 3.0;
const float HOME_CLEAR_MM   = 2.0;

// Motion locked until setup is verified
const bool MOTION_ALLOWED = true;

// Switch: NO = false, NC = true
const bool SWITCH_NC = false;

// Pulse intervals in microseconds
const unsigned long MOVE_INTERVAL = 2000;
const unsigned long HOME_FAST     = 4000;
const unsigned long HOME_SLOW     = 8000;

const unsigned long HOME_TIMEOUT = 90000UL;
const unsigned long MOVE_TIMEOUT = 60000UL;

// Controller states
enum State {
  IDLE,
  SEARCH_HOME,
  BACKOFF,
  SLOW_APPROACH,
  CLEAR_SWITCH,
  MOVING,
  READY,
  FAULT
};

State state = IDLE;

bool homed = false;
bool pendingMove = false;

long positionSteps = 0;
long targetSteps = 0;
long requestedSteps = 0;
long phaseSteps = 0;

unsigned long lastStep = 0;
unsigned long operationStart = 0;

bool switchTiming = false;
unsigned long switchStart = 0;

char buffer[40];
byte bufferIndex = 0;
bool overflow = false;

// =========================================
// BASIC FUNCTIONS
// =========================================

long mmToSteps(float mm) {
  return lround(mm * PULSES_PER_MM);
}

bool switchPressed() {
  int value = digitalRead(HOME_PIN);

  return SWITCH_NC ?
    value == HIGH : value == LOW;
}

bool isHoming() {
  return state == SEARCH_HOME ||
         state == BACKOFF ||
         state == SLOW_APPROACH ||
         state == CLEAR_SWITCH;
}

void enableMotor(bool enable) {
  digitalWrite(ENA_PIN,
    enable ? ENABLE_DRIVER : DISABLE_DRIVER);
}

void fault(const __FlashStringHelper *reason) {

  digitalWrite(STEP_PIN, HIGH);
  enableMotor(false);

  homed = false;
  pendingMove = false;
  state = FAULT;

  Serial.print(F("FAULT "));
  Serial.println(reason);
}

void setPhase(State nextState) {

  state = nextState;
  phaseSteps = 0;
  switchTiming = false;
  lastStep = micros();
}

// Debounce switch without blocking movement loop
bool stableSwitch(bool expected) {

  if (switchPressed() != expected) {
    switchTiming = false;
    return false;
  }

  if (!switchTiming) {
    switchTiming = true;
    switchStart = millis();
    return false;
  }

  return millis() - switchStart >= 20;
}

// Generate one complete motor pulse
bool makeStep(byte direction,
              unsigned long interval) {

  unsigned long now = micros();

  if (now - lastStep < interval) {
    return false;
  }

  digitalWrite(DIR_PIN, direction);
  delayMicroseconds(20);

  digitalWrite(STEP_PIN, LOW);
  delayMicroseconds(20);
  digitalWrite(STEP_PIN, HIGH);

  lastStep = micros();

  return true;
}

// =========================================
// START MOVEMENT
// =========================================

void startMove(long destination) {

  if (!homed ||
      destination < 0 ||
      destination > mmToSteps(MAX_POSITION_MM)) {

    fault(F("INVALID_POSITION"));
    return;
  }

  targetSteps = destination;
  operationStart = millis();

  setPhase(MOVING);

  Serial.println(F("EVENT MOVING"));
}

void startHoming(bool moveAfter, long destination) {

  homed = false;
  pendingMove = moveAfter;
  requestedSteps = destination;

  enableMotor(true);
  operationStart = millis();

  if (switchPressed()) {
    setPhase(BACKOFF);
  } else {
    setPhase(SEARCH_HOME);
  }

  Serial.println(F("EVENT HOMING"));
}

void finishHoming() {

  positionSteps = 0;
  homed = true;

  Serial.println(F("EVENT HOMED"));

  if (pendingMove) {

    pendingMove = false;
    startMove(requestedSteps);

  } else {

    state = READY;
    Serial.println(F("EVENT HOME_READY"));
  }
}

// =========================================
// HOMING STATE MACHINE
// =========================================

void updateHoming() {

  if (!isHoming()) return;

  if (millis() - operationStart >= HOME_TIMEOUT) {
    fault(F("HOME_TIMEOUT"));
    return;
  }

  switch (state) {

    case SEARCH_HOME:

      if (switchPressed()) {

        if (stableSwitch(true)) {
          setPhase(BACKOFF);
          Serial.println(F("EVENT BACKOFF"));
        }

        return;
      }

      switchTiming = false;

      if (phaseSteps >= mmToSteps(HOME_SEARCH_MM)) {
        fault(F("HOME_NOT_FOUND"));
        return;
      }

      if (makeStep(HOME_DIR, HOME_FAST)) {
        phaseSteps++;
      }

      break;

    case BACKOFF:

      if (phaseSteps >= mmToSteps(BACKOFF_MM)) {

        if (switchPressed()) {
          fault(F("SWITCH_NOT_RELEASED"));
          return;
        }

        if (stableSwitch(false)) {
          setPhase(SLOW_APPROACH);
          Serial.println(F("EVENT SLOW_APPROACH"));
        }

        return;
      }

      if (makeStep(AWAY_DIR, HOME_SLOW)) {
        phaseSteps++;
      }

      break;

    case SLOW_APPROACH:

      if (switchPressed()) {

        if (stableSwitch(true)) {
          setPhase(CLEAR_SWITCH);
          Serial.println(F("EVENT CLEAR_SWITCH"));
        }

        return;
      }

      switchTiming = false;

      if (phaseSteps >= mmToSteps(BACKOFF_MM + 1.0)) {
        fault(F("PRECISION_HOME_FAILED"));
        return;
      }

      if (makeStep(HOME_DIR, HOME_SLOW)) {
        phaseSteps++;
      }

      break;

    case CLEAR_SWITCH:

      if (phaseSteps >= mmToSteps(HOME_CLEAR_MM)) {

        if (switchPressed()) {
          fault(F("HOME_CLEAR_FAILED"));
          return;
        }

        if (stableSwitch(false)) {
          finishHoming();
        }

        return;
      }

      if (makeStep(AWAY_DIR, HOME_SLOW)) {
        phaseSteps++;
      }

      break;

    default:
      break;
  }
}

// =========================================
// ABSOLUTE POSITION CONTROL
// =========================================

void updateMovement() {

  if (state != MOVING) return;

  if (millis() - operationStart >= MOVE_TIMEOUT) {
    fault(F("MOVE_TIMEOUT"));
    return;
  }

  if (switchPressed()) {
    fault(F("UNEXPECTED_SWITCH"));
    return;
  }

  if (positionSteps == targetSteps) {

    state = READY;

    Serial.print(F("EVENT TARGET_REACHED "));
    Serial.println(positionSteps / PULSES_PER_MM, 2);

    return;
  }

  if (positionSteps < targetSteps) {

    if (makeStep(AWAY_DIR, MOVE_INTERVAL)) {
      positionSteps++;
    }

  } else {

    if (makeStep(HOME_DIR, MOVE_INTERVAL)) {
      positionSteps--;
    }
  }
}

// =========================================
// STATUS AND SERIAL COMMANDS
// =========================================

void printPosition() {

  Serial.print(F("POS_MM "));

  if (homed) {
    Serial.println(positionSteps / PULSES_PER_MM, 2);
  } else {
    Serial.println(F("UNKNOWN"));
  }
}

void printStatus() {

  Serial.print(F("STATE "));

  switch (state) {
    case IDLE:
      Serial.println(F("IDLE")); break;
    case SEARCH_HOME:
      Serial.println(F("SEARCH_HOME")); break;
    case BACKOFF:
      Serial.println(F("BACKOFF")); break;
    case SLOW_APPROACH:
      Serial.println(F("SLOW_APPROACH")); break;
    case CLEAR_SWITCH:
      Serial.println(F("CLEAR_SWITCH")); break;
    case MOVING:
      Serial.println(F("MOVING")); break;
    case READY:
      Serial.println(F("READY")); break;
    case FAULT:
      Serial.println(F("FAULT")); break;
  }

  Serial.print(F("HOMED "));
  Serial.println(homed);

  Serial.print(F("SWITCH "));
  Serial.println(
    switchPressed() ?
      F("PRESSED") : F("RELEASED")
  );

  printPosition();
}

void printHelp() {

  Serial.println(F("HOME"));
  Serial.println(F("GOTO <mm>"));
  Serial.println(F("POS"));
  Serial.println(F("STATUS"));
  Serial.println(F("STOP"));
  Serial.println(F("RESET"));
  Serial.println(F("HELP"));
  Serial.println(F("PING"));
}

void processCommand(char *cmd) {

  for (char *p = cmd; *p; p++) {
    *p = toupper((unsigned char)*p);
  }

  if (strcmp(cmd, "STOP") == 0) {
    fault(F("USER_STOP"));
    return;
  }

  if (strcmp(cmd, "POS") == 0) {
    printPosition();
    return;
  }

  if (strcmp(cmd, "STATUS") == 0) {
    printStatus();
    return;
  }

  if (strcmp(cmd, "HELP") == 0) {
    printHelp();
    return;
  }

  if (strcmp(cmd, "PING") == 0) {
    Serial.println(F("OK PONG"));
    return;
  }

  if (strcmp(cmd, "RESET") == 0) {

    if (state != FAULT) {
      Serial.println(F("ERR NOT_IN_FAULT"));
      return;
    }

    enableMotor(false);

    homed = false;
    pendingMove = false;
    state = IDLE;

    Serial.println(F("OK RESET"));
    return;
  }

  if (state == FAULT) {
    Serial.println(F("ERR RESET_REQUIRED"));
    return;
  }

  if (isHoming() || state == MOVING) {
    Serial.println(F("ERR BUSY"));
    return;
  }

  if (strcmp(cmd, "HOME") == 0) {

    if (!MOTION_ALLOWED) {
      Serial.println(F("ERR MOTION_LOCKED"));
      return;
    }

    Serial.println(F("OK HOME"));
    startHoming(false, 0);
    return;
  }

  if (strncmp(cmd, "GOTO ", 5) == 0) {

    char *end;
    double mm = strtod(cmd + 5, &end);

    if (end == cmd + 5 ||
        *end != '\0' ||
        !isfinite(mm) ||
        mm < 0 ||
        mm > MAX_POSITION_MM) {

      Serial.println(F("ERR POSITION_RANGE"));
      return;
    }

    if (!MOTION_ALLOWED) {
      Serial.println(F("ERR MOTION_LOCKED"));
      return;
    }

    Serial.println(F("OK GOTO"));

    long destination = mmToSteps(mm);

    if (!homed) {
      startHoming(true, destination);
    } else {
      startMove(destination);
    }

    return;
  }

  Serial.println(F("ERR UNKNOWN_COMMAND"));
}

void updateSerial() {

  byte count = 0;

  while (Serial.available() && count < 8) {

    count++;

    char c = Serial.read();

    if (c == '\n' || c == '\r') {

      if (overflow) {
        Serial.println(F("ERR COMMAND_TOO_LONG"));

      } else if (bufferIndex > 0) {

        buffer[bufferIndex] = '\0';
        processCommand(buffer);
      }

      bufferIndex = 0;
      overflow = false;

    } else if (!overflow) {

      if (bufferIndex < sizeof(buffer) - 1) {
        buffer[bufferIndex++] = c;
      } else {
        overflow = true;
      }
    }
  }
}

// =========================================
// INITIALIZATION
// =========================================

void setup() {

  digitalWrite(STEP_PIN, HIGH);
  digitalWrite(DIR_PIN, HOME_DIR);
  digitalWrite(ENA_PIN, DISABLE_DRIVER);

  digitalWrite(ROLLER_PWM, LOW);
  digitalWrite(ROLLER_IN1, LOW);
  digitalWrite(ROLLER_IN2, LOW);
  digitalWrite(RELAY_PIN, LOW);

  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  pinMode(ENA_PIN, OUTPUT);

  pinMode(ROLLER_PWM, OUTPUT);
  pinMode(ROLLER_IN1, OUTPUT);
  pinMode(ROLLER_IN2, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  pinMode(HOME_PIN, INPUT_PULLUP);

  Serial.begin(9600);

  Serial.println(F("READY SLIDER_CONTROLLER_V2"));
  Serial.println(F("LEAD_MM 8 PROVISIONAL"));
  Serial.println(F("PULSES_PER_MM 200"));
  Serial.println(F("MAX_POSITION_MM 20"));
  Serial.println(F("HOME_SWITCH NO"));

  if (!MOTION_ALLOWED) {
    Serial.println(F("WARNING MOTION_LOCKED"));
  }

  printHelp();
}

// =========================================
// MAIN LOOP
// =========================================

void loop() {

  updateSerial();

  if (homed && switchPressed()) {
    fault(F("UNEXPECTED_SWITCH"));
  }

  updateHoming();
  updateMovement();
}
