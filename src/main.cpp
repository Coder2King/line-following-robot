#include <Arduino.h>
#include <Servo.h> 

/*
 * FINAL ROBOT CODE
 * Updates: 
 * 1. Sensor Scale Adjusted: Raw 600 now equals "9" on display.
 * 2. Features: Skip Calibration, Line Follow, Workstation Stop, Obstacle Clear.
 */

// --- PIN DEFINITIONS ---
// 7-Segment (Shift Register)
const int dataPin   = 2;  // DS
const int latchPin  = 3;  // ST_CP
const int clockPin  = 4;  // SH_CP

// Motors
const int enA = 5;  // Right Speed
const int enB = 6;  // Left Speed
const int in1 = 7, in2 = 8;   // Right Direction
const int in3 = 12, in4 = 13; // Left Direction

// Input
const int buttonPin = 10;

// Sensors (IR)
const int irMain = A0; 
const int irLeft = A1; 
const int irAssist = A2; 
const int irRight = A3;
const int IR_PINS[] = {irMain, irLeft, irAssist, irRight}; 
const int NUM_SENSORS = 4;

// Ultrasonic & Servo
const int trigPin = A4;
const int echoPin = A5;
Servo myServo; 
const int servoPin = 11;

// --- DISPLAY SEGMENTS ---
const byte segA = 1 << 0; const byte segB = 1 << 1; 
const byte segC = 1 << 2; const byte segD = 1 << 3; 
const byte segE = 1 << 4; const byte segF = 1 << 5; 
const byte segG = 1 << 6; const byte segDP = 1 << 7;

// Special Characters
const byte charC = (segA | segD | segE | segF);
const byte charA = (segA | segB | segC | segE | segF | segG);
const byte charL = (segD | segE | segF);
const byte charF = (segA | segE | segF | segG); 
const byte blank = 0;
const byte digitPatterns[10] = {
  0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

// --- SETTINGS ---
const int CRUISE_SPEED = 90; 
const int TURN_SPEED   = 120; 
const int NUDGE_SPEED  = 60;  
const float LEFT_MOTOR_BIAS = 1.0; 
const int CLEAR_DIST   = 15; // Distance to STOP and Clear (cm)
const int WARN_DIST    = 30; // Distance to light up DP (cm)

// --- STATE MACHINE ---
enum RobotState { 
  STATE_IDLE, 
  STATE_CHECK_SKIP,  
  STATE_CALIBRATING, 
  STATE_READY, 
  STATE_RUNNING 
};
RobotState currentState = STATE_IDLE;

// --- VARIABLES ---
int minReadings[NUM_SENSORS];
int maxReadings[NUM_SENSORS];
int thresholds[NUM_SENSORS]; 
bool sL_Outer, sL_Inner, sR_Inner, sR_Outer; 
int obstacleCount = 0; 
int lapCount = 0;
long currentDistance = 100;
unsigned long skipStartTime = 0; 

// --- PROTOTYPES ---
void showPattern(byte pattern);
void displayDigit(int num);
int mapToSingleDigit(int rawValue);
void updateDashboard(); 
void motorControl();
void stopMotors();
void performCalibration();
void performObstacleClearance();
void handleWorkstationStop();
long readUltrasonic();

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(dataPin, OUTPUT); pinMode(latchPin, OUTPUT); pinMode(clockPin, OUTPUT);
  pinMode(enA, OUTPUT); pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT); pinMode(in2, OUTPUT); pinMode(in3, OUTPUT); pinMode(in4, OUTPUT);
  
  pinMode(trigPin, OUTPUT); pinMode(echoPin, INPUT);
  
  myServo.attach(servoPin);
  myServo.write(90); 

  // Default Init
  for(int i=0; i<NUM_SENSORS; i++) {
    minReadings[i] = 600; maxReadings[i] = 0; thresholds[i] = 300; 
  }
  Serial.begin(9600);
  stopMotors();
}

void loop() {
  switch (currentState) {
    
    // --- 1. WAITING FOR USER ---
    case STATE_IDLE:
      // Pulse "C-A-L"
      static long lastSwitch = 0;
      static int calStep = 0;
      if (millis() - lastSwitch > 500) {
        lastSwitch = millis();
        if(calStep == 0) showPattern(charC);
        else if(calStep == 1) showPattern(charA);
        else if(calStep == 2) showPattern(charL);
        else showPattern(blank);
        calStep = (calStep + 1) % 4;
      }
      
      // On First Press -> Go to Check Skip
      if (digitalRead(buttonPin) == LOW) {
        delay(500); // Debounce
        skipStartTime = millis();
        currentState = STATE_CHECK_SKIP;
      }
      break;

    // --- 2. CHECK SKIP WINDOW ---
    case STATE_CHECK_SKIP:
      // Display Dash "-"
      showPattern(segG); 

      // If Button Pressed AGAIN within 2 seconds -> SKIP
      if (digitalRead(buttonPin) == LOW) {
        delay(500); 
        currentState = STATE_READY; 
      }
      
      // If 2 seconds pass without press -> CALIBRATE
      if (millis() - skipStartTime > 2000) {
        currentState = STATE_CALIBRATING;
      }
      break;

    // --- 3. CALIBRATION ROUTINE ---
    case STATE_CALIBRATING:
      performCalibration(); 
      currentState = STATE_READY;
      break;

    // --- 4. READY TO RUN ---
    case STATE_READY:
      showPattern(charF); // "Ready/Finished"
      
      if (digitalRead(buttonPin) == LOW) {
        // RESUME SEQUENCE
        showPattern(blank);
        // Blind Push 0.4s
        digitalWrite(in1, HIGH); digitalWrite(in2, LOW); 
        digitalWrite(in3, HIGH); digitalWrite(in4, LOW); 
        analogWrite(enA, CRUISE_SPEED); analogWrite(enB, (int)(CRUISE_SPEED * LEFT_MOTOR_BIAS));
        delay(400); 
        
        currentState = STATE_RUNNING;
      }
      break;

    // --- 5. LINE FOLLOWING ---
    case STATE_RUNNING:
      currentDistance = readUltrasonic();

      if (currentDistance < CLEAR_DIST && currentDistance > 0) {
        performObstacleClearance(); 
      }
      else {
        sL_Inner = (analogRead(irMain) > thresholds[0]);   
        sL_Outer = (analogRead(irLeft) > thresholds[1]);   
        sR_Inner = (analogRead(irAssist) > thresholds[2]); 
        sR_Outer = (analogRead(irRight) > thresholds[3]);  

        if (sL_Outer && sL_Inner && sR_Inner && sR_Outer) {
             handleWorkstationStop();
        } 
        else {
             motorControl();
             updateDashboard();
        }
      }
      
      if (digitalRead(buttonPin) == LOW) {
        stopMotors(); delay(500); currentState = STATE_READY;
      }
      break;
  }
}

// ==========================================
//    FUNCTIONS
// ==========================================

void handleWorkstationStop() {
  stopMotors();
  lapCount++;
  if(lapCount > 9) lapCount = 9;
  displayDigit(lapCount);
  delay(2000);
  currentState = STATE_READY;
}

void performObstacleClearance() {
  stopMotors();
  displayDigit(obstacleCount); delay(2000);
  myServo.write(0);   showPattern(segG | segB); delay(1000);
  myServo.write(90);  showPattern(segG);        delay(1000);
  myServo.write(180); showPattern(segG | segC); delay(1000);
  myServo.write(90); 
  obstacleCount++;
  if(obstacleCount > 9) obstacleCount = 9;
  displayDigit(obstacleCount); delay(2000);
}

void motorControl() {
  if (sL_Outer) {
    digitalWrite(in1, LOW); digitalWrite(in2, HIGH); 
    digitalWrite(in3, HIGH); digitalWrite(in4, LOW); 
    analogWrite(enA, TURN_SPEED); analogWrite(enB, TURN_SPEED);
  }
  else if (sR_Outer) {
    digitalWrite(in1, HIGH); digitalWrite(in2, LOW); 
    digitalWrite(in3, LOW); digitalWrite(in4, HIGH); 
    analogWrite(enA, TURN_SPEED); analogWrite(enB, TURN_SPEED);
  }
  else if (sL_Inner && sR_Inner) {
    digitalWrite(in1, HIGH); digitalWrite(in2, LOW); 
    digitalWrite(in3, HIGH); digitalWrite(in4, LOW); 
    analogWrite(enA, CRUISE_SPEED); analogWrite(enB, (int)(CRUISE_SPEED * LEFT_MOTOR_BIAS));
  }
  else if (sL_Inner && !sR_Inner) {
    digitalWrite(in1, HIGH); digitalWrite(in2, LOW); 
    digitalWrite(in3, HIGH); digitalWrite(in4, LOW); 
    analogWrite(enA, CRUISE_SPEED); analogWrite(enB, NUDGE_SPEED);
  }
  else if (!sL_Inner && sR_Inner) {
    digitalWrite(in1, HIGH); digitalWrite(in2, LOW); 
    digitalWrite(in3, HIGH); digitalWrite(in4, LOW); 
    analogWrite(enA, NUDGE_SPEED); analogWrite(enB, (int)(CRUISE_SPEED * LEFT_MOTOR_BIAS));
  }
  else if (!sL_Outer && !sL_Inner && !sR_Inner && !sR_Outer) {
    digitalWrite(in1, HIGH); digitalWrite(in2, LOW); 
    digitalWrite(in3, HIGH); digitalWrite(in4, LOW); 
    analogWrite(enA, CRUISE_SPEED); analogWrite(enB, (int)(CRUISE_SPEED * LEFT_MOTOR_BIAS));
  }
  else {
    stopMotors();
  }
}

long readUltrasonic() {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000); 
  if (duration == 0) return 999; 
  return duration * 0.034 / 2;
}

void updateDashboard() {
  byte dashboard = 0;
  if (sL_Outer || (sL_Inner && !sR_Inner)) dashboard |= segA;
  else if (sR_Outer || (!sL_Inner && sR_Inner)) dashboard |= segD;
  else if (sL_Inner && sR_Inner) dashboard |= segG;
  else if (!sL_Outer && !sL_Inner && !sR_Inner && !sR_Outer) dashboard |= segG;
  if (sR_Outer || sR_Inner) dashboard |= segB;
  if (sL_Outer || sL_Inner) dashboard |= segC;
  if (currentState == STATE_RUNNING) { dashboard |= segF; dashboard |= segE; }
  if (currentDistance < WARN_DIST) { dashboard |= segDP; }
  showPattern(dashboard);
}

void performCalibration() {
  showPattern(segG); 
  unsigned long startTime = millis();
  while (millis() - startTime < 5000) {
    for (int i = 0; i < NUM_SENSORS; i++) {
      int val = analogRead(IR_PINS[i]);
      if (val < minReadings[i]) minReadings[i] = val;
      if (val > maxReadings[i]) maxReadings[i] = val;
    }
  }
  for (int i = 0; i < NUM_SENSORS; i++) {
    thresholds[i] = (minReadings[i] + maxReadings[i]) / 2;
    for(int k=0;k<3;k++) { displayDigit(i+1); delay(100); showPattern(blank); delay(50); }
    delay(500);
    displayDigit(mapToSingleDigit(minReadings[i])); delay(1000);
    displayDigit(mapToSingleDigit(thresholds[i])); delay(1000);
    displayDigit(mapToSingleDigit(maxReadings[i])); delay(1000);
    showPattern(blank); delay(500);
  }
}

void stopMotors() {
  digitalWrite(in1, LOW); digitalWrite(in2, LOW);
  digitalWrite(in3, LOW); digitalWrite(in4, LOW);
  analogWrite(enA, 0); analogWrite(enB, 0);
}

void showPattern(byte pattern) {
  digitalWrite(latchPin, LOW);
  shiftOut(dataPin, clockPin, MSBFIRST, pattern);
  digitalWrite(latchPin, HIGH);
}

void displayDigit(int num) {
  if (num >= 0 && num <= 9) showPattern(digitPatterns[num]);
  else showPattern(blank);
}

// --- UPDATED SENSOR MAPPING ---
// Requirement Adjustment: User's max sensor reading is ~600.
// We map 0-600 to 0-9 so the display shows the full range.
int mapToSingleDigit(int rawValue) {
  // Use map(value, low_bound, high_bound, out_low, out_high)
  // We assume max reading is 600. 
  int mappedVal = map(rawValue, 0, 600, 0, 9); 
  
  // Clamp values to ensure we never send >9 or <0
  if (mappedVal > 9) mappedVal = 9; 
  if (mappedVal < 0) mappedVal = 0;
  
  return mappedVal;
}