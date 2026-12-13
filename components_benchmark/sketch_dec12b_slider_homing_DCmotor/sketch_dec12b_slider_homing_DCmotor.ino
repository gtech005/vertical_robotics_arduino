
#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

// =========================================
// TOOL CONTROLLER V3.0
// Slider + DC Roller
// Serial: 9600 baud, Newline
// =========================================

// ---------- PIN CONFIGURATION ----------

const byte STEP_PIN = 2;
const byte DIR_PIN  = 3;
const byte ENA_PIN  = 6;
const byte HOME_PIN = 8;

const byte ROLLER_PWM = 5;
const byte ROLLER_IN1 = 4;
const byte ROLLER_IN2 = A5;

const byte RELAY_PIN = 7;

// ---------- SLIDER CONFIGURATION ----------

const byte HOME_DIR = LOW;
const byte AWAY_DIR = HIGH;

const byte ENABLE_DRIVER  = HIGH;
const byte DISABLE_DRIVER = LOW;

const bool SWITCH_NC = false;

// Retain previously tested configuration
const bool MOTION_ALLOWED = true;

const float SCREW_LEAD = 8.0;
const long PULSES_PER_REV = 1600;

const float PULSES_PER_MM =
    PULSES_PER_REV / SCREW_LEAD;

const float MAX_POSITION_MM = 20.0;
const float HOME_SEARCH_MM  = 30.0;
const float BACKOFF_MM      = 3.0;
const float HOME_CLEAR_MM   = 2.0;

const unsigned long MOVE_INTERVAL = 2000;
const unsigned long HOME_FAST = 4000;
const unsigned long HOME_SLOW = 8000;

const unsigned long HOME_TIMEOUT = 90000UL;
const unsigned long MOVE_TIMEOUT = 60000UL;

// ---------- ROLLER CONFIGURATION ----------

const unsigned long ROLLER_TIMEOUT = 30000UL;

// Delay before allowing slider motion
// after roller output is switched off.
const unsigned long ROLLER_SETTLE_MS = 2000UL;

byte rollerSpeed = 128;

bool rollerRunning = false;
bool rollerSettling = false;

unsigned long rollerStart = 0;
unsigned long rollerStopTime = 0;

// ---------- CONTROLLER STATES ----------

enum State {
  IDLE,
  SEARCH_HOME,
  BACKOFF,
  SLOW_APPROACH,
  CLEAR_SWITCH,
  MOVING,
  READY,
  ROLLER_RUNNING,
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

// ---------- SERIAL BUFFER ----------

char buffer[40];
byte bufferIndex = 0;
bool overflow = false;

// =========================================
// BASIC SLIDER FUNCTIONS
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

// =========================================
// ROLLER CONTROL
// =========================================

void rollerOff() {

  analogWrite(ROLLER_PWM, 0);

  digitalWrite(ROLLER_IN1, LOW);
  digitalWrite(ROLLER_IN2, LOW);

  if (rollerRunning) {
    rollerStopTime = millis();
    rollerSettling = true;
  }

  rollerRunning = false;

  if (state == ROLLER_RUNNING) {
    state = READY;
  }
}

void rollerOn() {

  if (!homed || state != READY) {
    Serial.println(F("ERR SLIDER_NOT_READY"));
    return;
  }

  if (switchPressed()) {
    Serial.println(F("ERR HOME_SWITCH_ACTIVE"));
    return;
  }

  if (rollerSettling) {
    Serial.println(F("ERR ROLLER_SETTLING"));
    return;
  }

  if (positionSteps <= 0) {
    Serial.println(F("ERR SLIDER_AT_HOME"));
    return;
  }

  // Previously tested forward direction.
  digitalWrite(ROLLER_IN1, HIGH);
  digitalWrite(ROLLER_IN2, LOW);

  analogWrite(ROLLER_PWM, rollerSpeed);

  rollerRunning = true;
  rollerStart = millis();

  state = ROLLER_RUNNING;

  Serial.println(F("OK ROLLER ON"));
}

void setRollerSpeed(byte speedValue) {

  rollerSpeed = speedValue;

  if (rollerRunning) {
    analogWrite(ROLLER_PWM, rollerSpeed);
  }

  Serial.print(F("OK SPEED "));
  Serial.println(rollerSpeed);
}

// =========================================
// FAULT HANDLING
// =========================================

void fault(const __FlashStringHelper *reason) {

  // Relay remains OFF in V3.0.
  digitalWrite(RELAY_PIN, LOW);

  rollerOff();

  digitalWrite(STEP_PIN, HIGH);
  enableMotor(false);

  homed = false;
  pendingMove = false;

  state = FAULT;

  Serial.print(F("FAULT "));
  Serial.println(reason);
}

// =========================================
// SLIDER MOTION FUNCTIONS
// =========================================

void setPhase(State nextState) {

  state = nextState;

  phaseSteps = 0;
  switchTiming = false;

  lastStep = micros();
}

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

void startMove(long destination) {

  if (rollerRunning || rollerSettling) {
    fault(F("ROLLER_MOTION_INTERLOCK"));
    return;
  }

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

void startHoming(bool moveAfter,
                 long destination) {

  if (rollerRunning || rollerSettling) {
    fault(F("ROLLER_MOTION_INTERLOCK"));
    return;
  }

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

      if (phaseSteps >=
          mmToSteps(BACKOFF_MM + 1.0)) {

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

    Serial.println(
      positionSteps / PULSES_PER_MM, 2
    );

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
// SYSTEM MONITORING
// =========================================

void updateMonitoring() {

  if (rollerSettling &&
      millis() - rollerStopTime >= ROLLER_SETTLE_MS) {

    rollerSettling = false;

    Serial.println(F("EVENT ROLLER_SETTLED"));
  }

  if (state == FAULT) return;

  if (homed && switchPressed()) {

    fault(F("UNEXPECTED_SWITCH"));
    return;
  }

  if (rollerRunning &&
      millis() - rollerStart >= ROLLER_TIMEOUT) {

    fault(F("ROLLER_TIMEOUT"));
    return;
  }
}

// =========================================
// STATUS FUNCTIONS
// =========================================

void printPosition() {

  Serial.print(F("POS_MM "));

  if (homed) {

    Serial.println(
      positionSteps / PULSES_PER_MM, 2
    );

  } else {

    Serial.println(F("UNKNOWN"));
  }
}

void printStatus() {

  Serial.print(F("STATE "));

  switch (state) {

    case IDLE:
      Serial.println(F("IDLE"));
      break;

    case SEARCH_HOME:
      Serial.println(F("SEARCH_HOME"));
      break;

    case BACKOFF:
      Serial.println(F("BACKOFF"));
      break;

    case SLOW_APPROACH:
      Serial.println(F("SLOW_APPROACH"));
      break;

    case CLEAR_SWITCH:
      Serial.println(F("CLEAR_SWITCH"));
      break;

    case MOVING:
      Serial.println(F("MOVING"));
      break;

    case READY:
      Serial.println(F("READY"));
      break;

    case ROLLER_RUNNING:
      Serial.println(F("ROLLER_RUNNING"));
      break;

    case FAULT:
      Serial.println(F("FAULT"));
      break;
  }

  Serial.print(F("HOMED "));
  Serial.println(homed);

  Serial.print(F("SWITCH "));

  Serial.println(
    switchPressed() ?
      F("PRESSED") : F("RELEASED")
  );

  printPosition();

  Serial.print(F("ROLLER "));

  Serial.println(
    rollerRunning ? F("ON") : F("OFF")
  );

  Serial.print(F("PWM "));
  Serial.println(rollerSpeed);

  Serial.print(F("ROLLER_SETTLING "));
  Serial.println(rollerSettling);

  Serial.println(F("RELAY OFF"));
}

void printHelp() {

  Serial.println(F("HOME"));
  Serial.println(F("GOTO <mm>"));
  Serial.println(F("ROLLER ON"));
  Serial.println(F("ROLLER OFF"));
  Serial.println(F("SPEED <1-255>"));
  Serial.println(F("POS"));
  Serial.println(F("STATUS"));
  Serial.println(F("STOP"));
  Serial.println(F("RESET"));
  Serial.println(F("PING"));
  Serial.println(F("HELP"));
}

// =========================================
// SERIAL COMMAND PROCESSING
// =========================================

void processCommand(char *cmd) {

  for (char *p = cmd; *p; p++) {
    *p = toupper((unsigned char)*p);
  }

  // Commands accepted in all states.

  if (strcmp(cmd, "STOP") == 0) {

    fault(F("USER_STOP"));
    return;
  }

  if (strcmp(cmd, "ROLLER OFF") == 0) {

    rollerOff();

    Serial.println(F("OK ROLLER OFF"));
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

    rollerOff();
    enableMotor(false);

    digitalWrite(RELAY_PIN, LOW);

    homed = false;
    pendingMove = false;

    state = IDLE;

    Serial.println(F("OK RESET"));
    return;
  }

  // Block operational commands in FAULT.

  if (state == FAULT) {

    Serial.println(F("ERR RESET_REQUIRED"));
    return;
  }

  // Roller commands.

  if (strcmp(cmd, "ROLLER ON") == 0) {

    if (rollerRunning) {

      Serial.println(F("ERR ALREADY_RUNNING"));
      return;
    }

    rollerOn();
    return;
  }

  if (strncmp(cmd, "SPEED ", 6) == 0) {

    char *end;

    long value = strtol(cmd + 6, &end, 10);

    if (end == cmd + 6 ||
        *end != '\0' ||
        value < 1 ||
        value > 255) {

      Serial.println(F("ERR SPEED_RANGE"));
      return;
    }

    setRollerSpeed((byte)value);
    return;
  }

  // Slider commands.

  if (strcmp(cmd, "HOME") == 0 ||
      strncmp(cmd, "GOTO ", 5) == 0) {

    if (!MOTION_ALLOWED) {

      Serial.println(F("ERR MOTION_LOCKED"));
      return;
    }

    if (rollerRunning) {

      Serial.println(F("ERR ROLLER_RUNNING"));
      return;
    }

    if (rollerSettling) {

      Serial.println(F("ERR ROLLER_SETTLING"));
      return;
    }

    if (isHoming() || state == MOVING) {

      Serial.println(F("ERR BUSY"));
      return;
    }

    if (strcmp(cmd, "HOME") == 0) {

      Serial.println(F("OK HOME"));

      startHoming(false, 0);

      return;
    }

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

    long destination = mmToSteps(mm);

    Serial.println(F("OK GOTO"));

    if (!homed) {

      startHoming(true, destination);

    } else {

      startMove(destination);
    }

    return;
  }

  Serial.println(F("ERR UNKNOWN_COMMAND"));
}

// =========================================
// SERIAL RECEIVER
// =========================================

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

  rollerOff();

  Serial.begin(9600);

  Serial.println(F("========================"));
  Serial.println(F("TOOL CONTROLLER V3.0"));
  Serial.println(F("SLIDER + ROLLER"));
  Serial.println(F("========================"));

  Serial.println(F("BAUD 9600"));
  Serial.println(F("HOME_SWITCH NO"));
  Serial.println(F("LEAD_MM 8 PROVISIONAL"));
  Serial.println(F("MAX_POSITION_MM 20"));
  Serial.println(F("ROLLER_TIMEOUT_MS 30000"));
  Serial.println(F("RELAY DISABLED"));

  printHelp();
}

// =========================================
// MAIN LOOP
// =========================================

void loop() {

  updateMonitoring();

  updateSerial();

  updateMonitoring();

  updateHoming();

  updateMovement();
}
