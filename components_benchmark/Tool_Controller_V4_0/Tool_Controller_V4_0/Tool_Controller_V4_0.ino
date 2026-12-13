#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

// V4.0: supervised bench test ONLY. Trimmer physically disconnected.
const byte STEP_PIN=2, DIR_PIN=3, ENA_PIN=6, HOME_PIN=8;
const byte ROLLER_PWM=5, ROLLER_IN1=4, ROLLER_IN2=A5, RELAY_PIN=7;
const byte HOME_DIR=LOW, AWAY_DIR=HIGH;
const byte ENABLE_DRIVER=HIGH, DISABLE_DRIVER=LOW;
const bool SWITCH_NC=false, MOTION_ALLOWED=true, RELAY_BENCH_TEST=true;
const byte RELAY_ON_LEVEL=HIGH, RELAY_OFF_LEVEL=LOW;
const float SCREW_LEAD=8.0;
const long PULSES_PER_REV=1600;
const float PULSES_PER_MM=PULSES_PER_REV/SCREW_LEAD;
const float MAX_POSITION_MM=20.0, HOME_SEARCH_MM=30.0;
const float BACKOFF_MM=3.0, HOME_CLEAR_MM=2.0;
const unsigned long MOVE_INTERVAL=2000, HOME_FAST=4000, HOME_SLOW=8000;
const unsigned long HOME_TIMEOUT=90000UL, MOVE_TIMEOUT=60000UL;
const unsigned long ROLLER_TIMEOUT=30000UL, ROLLER_SETTLE_MS=2000UL;

enum State { IDLE, SEARCH_HOME, BACKOFF, SLOW_APPROACH, CLEAR_SWITCH,
             MOVING, READY, ROLLER_RUNNING, HARVESTING, FAULT };
State state=IDLE;
byte rollerSpeed=128;
bool rollerRunning=false, rollerSettling=false, trimmerRunning=false;
unsigned long rollerStart=0, rollerStopTime=0;
bool homed=false, pendingMove=false;
long positionSteps=0, targetSteps=0, requestedSteps=0, phaseSteps=0;
unsigned long lastStep=0, operationStart=0, switchStart=0;
bool switchTiming=false;
char buffer[40];
byte bufferIndex=0;
bool overflow=false;

long mmToSteps(float mm) { return lround(mm*PULSES_PER_MM); }
bool switchPressed() {
  int value=digitalRead(HOME_PIN);
  return SWITCH_NC ? value==HIGH : value==LOW;
}
bool isHoming() {
  return state==SEARCH_HOME || state==BACKOFF || state==SLOW_APPROACH || state==CLEAR_SWITCH;
}
void enableMotor(bool enable) { digitalWrite(ENA_PIN,enable?ENABLE_DRIVER:DISABLE_DRIVER); }

// Relay state is commanded state, not measured blade rotation.
void trimmerOff() {
  digitalWrite(RELAY_PIN,RELAY_OFF_LEVEL);
  trimmerRunning=false;
  if(state==HARVESTING) state=rollerRunning?ROLLER_RUNNING:READY;
}
void trimmerOn() {
  if(!RELAY_BENCH_TEST) { Serial.println(F("ERR RELAY_DISABLED")); return; }
  if(trimmerRunning) { Serial.println(F("ERR TRIMMER_ALREADY_ON")); return; }
  if(!homed || positionSteps<=0) { Serial.println(F("ERR SLIDER_NOT_READY")); return; }
  if(!rollerRunning || state!=ROLLER_RUNNING) { Serial.println(F("ERR ROLLER_NOT_RUNNING")); return; }
  if(switchPressed()) { Serial.println(F("ERR HOME_SWITCH_ACTIVE")); return; }
  digitalWrite(RELAY_PIN,RELAY_ON_LEVEL);
  trimmerRunning=true;
  state=HARVESTING;
  Serial.println(F("OK TRIMMER ON"));
}
void rollerOff() {
  trimmerOff();
  analogWrite(ROLLER_PWM,0);
  digitalWrite(ROLLER_IN1,LOW);
  digitalWrite(ROLLER_IN2,LOW);
  if(rollerRunning) { rollerStopTime=millis(); rollerSettling=true; }
  rollerRunning=false;
  if(state==ROLLER_RUNNING || state==HARVESTING) state=READY;
}
void rollerOn() {
  if(!homed || state!=READY) { Serial.println(F("ERR SLIDER_NOT_READY")); return; }
  if(switchPressed()) { Serial.println(F("ERR HOME_SWITCH_ACTIVE")); return; }
  if(rollerSettling) { Serial.println(F("ERR ROLLER_SETTLING")); return; }
  if(positionSteps<=0) { Serial.println(F("ERR SLIDER_AT_HOME")); return; }
  digitalWrite(ROLLER_IN1,HIGH);
  digitalWrite(ROLLER_IN2,LOW);
  analogWrite(ROLLER_PWM,rollerSpeed);
  rollerRunning=true;
  rollerStart=millis();
  state=ROLLER_RUNNING;
  Serial.println(F("OK ROLLER ON"));
}
void setRollerSpeed(byte value) {
  rollerSpeed=value;
  if(rollerRunning) analogWrite(ROLLER_PWM,rollerSpeed);
  Serial.print(F("OK SPEED ")); Serial.println(rollerSpeed);
}
void fault(const __FlashStringHelper *reason) {
  rollerOff();
  digitalWrite(STEP_PIN,HIGH);
  enableMotor(false);
  homed=false; pendingMove=false; state=FAULT;
  Serial.print(F("FAULT ")); Serial.println(reason);
}
void setPhase(State nextState) {
  state=nextState; phaseSteps=0; switchTiming=false; lastStep=micros();
}
bool stableSwitch(bool expected) {
  if(switchPressed()!=expected) { switchTiming=false; return false; }
  if(!switchTiming) { switchTiming=true; switchStart=millis(); return false; }
  return millis()-switchStart>=20;
}
bool makeStep(byte direction,unsigned long interval) {
  if(micros()-lastStep<interval) return false;
  digitalWrite(DIR_PIN,direction); delayMicroseconds(20);
  digitalWrite(STEP_PIN,LOW); delayMicroseconds(20); digitalWrite(STEP_PIN,HIGH);
  lastStep=micros(); return true;
}
void startMove(long destination) {
  if(rollerRunning || rollerSettling) { fault(F("ROLLER_MOTION_INTERLOCK")); return; }
  if(!homed || destination<0 || destination>mmToSteps(MAX_POSITION_MM)) {
    fault(F("INVALID_POSITION")); return;
  }
  targetSteps=destination; operationStart=millis(); setPhase(MOVING);
  Serial.println(F("EVENT MOVING"));
}
void startHoming(bool moveAfter,long destination) {
  if(rollerRunning || rollerSettling) { fault(F("ROLLER_MOTION_INTERLOCK")); return; }
  homed=false; pendingMove=moveAfter; requestedSteps=destination;
  enableMotor(true); operationStart=millis();
  setPhase(switchPressed()?BACKOFF:SEARCH_HOME);
  Serial.println(F("EVENT HOMING"));
}
void finishHoming() {
  positionSteps=0; homed=true; Serial.println(F("EVENT HOMED"));
  if(pendingMove) { pendingMove=false; startMove(requestedSteps); }
  else { state=READY; Serial.println(F("EVENT HOME_READY")); }
}
void updateHoming() {
  if(!isHoming()) return;
  if(millis()-operationStart>=HOME_TIMEOUT) { fault(F("HOME_TIMEOUT")); return; }
  switch(state) {
    case SEARCH_HOME:
      if(switchPressed()) {
        if(stableSwitch(true)) { setPhase(BACKOFF); Serial.println(F("EVENT BACKOFF")); }
        return;
      }
      switchTiming=false;
      if(phaseSteps>=mmToSteps(HOME_SEARCH_MM)) { fault(F("HOME_NOT_FOUND")); return; }
      if(makeStep(HOME_DIR,HOME_FAST)) phaseSteps++;
      break;
    case BACKOFF:
      if(phaseSteps>=mmToSteps(BACKOFF_MM)) {
        if(switchPressed()) { fault(F("SWITCH_NOT_RELEASED")); return; }
        if(stableSwitch(false)) { setPhase(SLOW_APPROACH); Serial.println(F("EVENT SLOW_APPROACH")); }
        return;
      }
      if(makeStep(AWAY_DIR,HOME_SLOW)) phaseSteps++;
      break;
    case SLOW_APPROACH:
      if(switchPressed()) {
        if(stableSwitch(true)) { setPhase(CLEAR_SWITCH); Serial.println(F("EVENT CLEAR_SWITCH")); }
        return;
      }
      switchTiming=false;
      if(phaseSteps>=mmToSteps(BACKOFF_MM+1.0)) { fault(F("PRECISION_HOME_FAILED")); return; }
      if(makeStep(HOME_DIR,HOME_SLOW)) phaseSteps++;
      break;
    case CLEAR_SWITCH:
      if(phaseSteps>=mmToSteps(HOME_CLEAR_MM)) {
        if(switchPressed()) { fault(F("HOME_CLEAR_FAILED")); return; }
        if(stableSwitch(false)) finishHoming();
        return;
      }
      if(makeStep(AWAY_DIR,HOME_SLOW)) phaseSteps++;
      break;
    default: break;
  }
}
void updateMovement() {
  if(state!=MOVING) return;
  if(millis()-operationStart>=MOVE_TIMEOUT) { fault(F("MOVE_TIMEOUT")); return; }
  if(switchPressed()) { fault(F("UNEXPECTED_SWITCH")); return; }
  if(positionSteps==targetSteps) {
    state=READY; Serial.print(F("EVENT TARGET_REACHED "));
    Serial.println(positionSteps/PULSES_PER_MM,2); return;
  }
  if(positionSteps<targetSteps) { if(makeStep(AWAY_DIR,MOVE_INTERVAL)) positionSteps++; }
  else { if(makeStep(HOME_DIR,MOVE_INTERVAL)) positionSteps--; }
}
void updateMonitoring() {
  if(rollerSettling && millis()-rollerStopTime>=ROLLER_SETTLE_MS) {
    rollerSettling=false; Serial.println(F("EVENT ROLLER_SETTLED"));
  }
  if(state==FAULT) return;
  if(homed && switchPressed()) { fault(F("UNEXPECTED_SWITCH")); return; }
  if(trimmerRunning && (!rollerRunning || !homed || state!=HARVESTING || positionSteps<=0)) {
    fault(F("TRIMMER_INTERLOCK")); return;
  }
  if(rollerRunning && millis()-rollerStart>=ROLLER_TIMEOUT) fault(F("ROLLER_TIMEOUT"));
}
void printPosition() {
  Serial.print(F("POS_MM "));
  if(homed) Serial.println(positionSteps/PULSES_PER_MM,2);
  else Serial.println(F("UNKNOWN"));
}
void printStatus() {
  Serial.print(F("STATE "));
  switch(state) {
    case IDLE: Serial.println(F("IDLE")); break;
    case SEARCH_HOME: Serial.println(F("SEARCH_HOME")); break;
    case BACKOFF: Serial.println(F("BACKOFF")); break;
    case SLOW_APPROACH: Serial.println(F("SLOW_APPROACH")); break;
    case CLEAR_SWITCH: Serial.println(F("CLEAR_SWITCH")); break;
    case MOVING: Serial.println(F("MOVING")); break;
    case READY: Serial.println(F("READY")); break;
    case ROLLER_RUNNING: Serial.println(F("ROLLER_RUNNING")); break;
    case HARVESTING: Serial.println(F("HARVESTING")); break;
    case FAULT: Serial.println(F("FAULT")); break;
  }
  Serial.print(F("HOMED ")); Serial.println(homed);
  Serial.print(F("SWITCH ")); Serial.println(switchPressed()?F("PRESSED"):F("RELEASED"));
  printPosition();
  Serial.print(F("ROLLER ")); Serial.println(rollerRunning?F("ON"):F("OFF"));
  Serial.print(F("PWM ")); Serial.println(rollerSpeed);
  Serial.print(F("ROLLER_SETTLING ")); Serial.println(rollerSettling);
  Serial.print(F("RELAY ")); Serial.println(trimmerRunning?F("ON"):F("OFF"));
  Serial.println(F("RELAY_MODE BENCH_TEST"));
}
void printHelp() {
  Serial.println(F("HOME\nGOTO <mm>\nROLLER ON\nROLLER OFF\nSPEED <1-255>\nTRIMMER ON\nTRIMMER OFF\nPOS\nSTATUS\nSTOP\nRESET\nPING\nHELP"));
}
void processCommand(char *cmd) {
  for(char *p=cmd;*p;p++) *p=toupper((unsigned char)*p);
  if(strcmp(cmd,"STOP")==0) { fault(F("USER_STOP")); return; }
  if(strcmp(cmd,"TRIMMER OFF")==0) { trimmerOff(); Serial.println(F("OK TRIMMER OFF")); return; }
  if(strcmp(cmd,"ROLLER OFF")==0) { rollerOff(); Serial.println(F("OK ROLLER OFF")); return; }
  if(strcmp(cmd,"POS")==0) { printPosition(); return; }
  if(strcmp(cmd,"STATUS")==0) { printStatus(); return; }
  if(strcmp(cmd,"HELP")==0) { printHelp(); return; }
  if(strcmp(cmd,"PING")==0) { Serial.println(F("OK PONG")); return; }
  if(strcmp(cmd,"RESET")==0) {
    if(state!=FAULT) { Serial.println(F("ERR NOT_IN_FAULT")); return; }
    rollerOff(); enableMotor(false); homed=false; pendingMove=false; state=IDLE;
    Serial.println(F("OK RESET")); return;
  }
  if(state==FAULT) { Serial.println(F("ERR RESET_REQUIRED")); return; }
  if(strcmp(cmd,"TRIMMER ON")==0) { trimmerOn(); return; }
  if(strcmp(cmd,"ROLLER ON")==0) {
    if(rollerRunning) { Serial.println(F("ERR ALREADY_RUNNING")); return; }
    rollerOn(); return;
  }
  if(strncmp(cmd,"SPEED ",6)==0) {
    char *end; long value=strtol(cmd+6,&end,10);
    if(end==cmd+6 || *end!='\0' || value<1 || value>255) { Serial.println(F("ERR SPEED_RANGE")); return; }
    setRollerSpeed((byte)value); return;
  }
  if(strcmp(cmd,"HOME")==0 || strncmp(cmd,"GOTO ",5)==0) {
    if(!MOTION_ALLOWED) { Serial.println(F("ERR MOTION_LOCKED")); return; }
    if(rollerRunning) { Serial.println(F("ERR ROLLER_RUNNING")); return; }
    if(rollerSettling) { Serial.println(F("ERR ROLLER_SETTLING")); return; }
    if(isHoming() || state==MOVING) { Serial.println(F("ERR BUSY")); return; }
    if(strcmp(cmd,"HOME")==0) { Serial.println(F("OK HOME")); startHoming(false,0); return; }
    char *end; double mm=strtod(cmd+5,&end);
    if(end==cmd+5 || *end!='\0' || !isfinite(mm) || mm<0 || mm>MAX_POSITION_MM) {
      Serial.println(F("ERR POSITION_RANGE")); return;
    }
    long destination=mmToSteps(mm); Serial.println(F("OK GOTO"));
    if(!homed) startHoming(true,destination); else startMove(destination);
    return;
  }
  Serial.println(F("ERR UNKNOWN_COMMAND"));
}
void updateSerial() {
  byte count=0;
  while(Serial.available() && count<8) {
    count++; char c=Serial.read();
    if(c=='\n' || c=='\r') {
      if(overflow) Serial.println(F("ERR COMMAND_TOO_LONG"));
      else if(bufferIndex>0) { buffer[bufferIndex]='\0'; processCommand(buffer); }
      bufferIndex=0; overflow=false;
    } else if(!overflow) {
      if(bufferIndex<sizeof(buffer)-1) buffer[bufferIndex++]=c;
      else overflow=true;
    }
  }
}
void setup() {
  digitalWrite(STEP_PIN,HIGH); digitalWrite(DIR_PIN,HOME_DIR); digitalWrite(ENA_PIN,DISABLE_DRIVER);
  digitalWrite(ROLLER_PWM,LOW); digitalWrite(ROLLER_IN1,LOW); digitalWrite(ROLLER_IN2,LOW);
  digitalWrite(RELAY_PIN,RELAY_OFF_LEVEL);
  pinMode(STEP_PIN,OUTPUT); pinMode(DIR_PIN,OUTPUT); pinMode(ENA_PIN,OUTPUT);
  pinMode(ROLLER_PWM,OUTPUT); pinMode(ROLLER_IN1,OUTPUT); pinMode(ROLLER_IN2,OUTPUT);
  pinMode(RELAY_PIN,OUTPUT); pinMode(HOME_PIN,INPUT_PULLUP);
  rollerOff(); Serial.begin(9600);
  Serial.println(F("========================\nTOOL CONTROLLER V4.0\nSLIDER + ROLLER + RELAY\n========================"));
  Serial.println(F("BAUD 9600\nHOME_SWITCH NO\nLEAD_MM 8 PROVISIONAL\nMAX_POSITION_MM 20\nROLLER_TIMEOUT_MS 30000\nRELAY_MODE BENCH_TEST"));
  printHelp();
}
void loop() { updateMonitoring(); updateSerial(); updateMonitoring(); updateHoming(); updateMovement(); }
