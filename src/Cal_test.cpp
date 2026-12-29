#include <Arduino.h>

/*
 * PHASE 2.1: ADVANCED CALIBRATION & DISPLAY
 * Input: Button (Pin 10), IR Sensors (A0-A3)
 * Output: 7-Segment (Shift Register: 2, 3, 4)
 */

// --- PINS ---
const int buttonPin = 10;
const int dataPin   = 2;  // DS
const int latchPin  = 3;  // ST_CP
const int clockPin  = 4;  // SH_CP
const int IR_PINS[] = {A0, A1, A2, A3}; 
const int NUM_SENSORS = 4;

// --- SEGMENT BITS ---
const byte segA  = 1 << 0; 
const byte segB  = 1 << 1; 
const byte segC  = 1 << 2; 
const byte segD  = 1 << 3; 
const byte segE  = 1 << 4; 
const byte segF  = 1 << 5; 
const byte segG  = 1 << 6; 
const byte segDP = 1 << 7; 

// --- PATTERNS ---
// Numbers 0-9
const byte digitPatterns[10] = {
  (segA | segB | segC | segD | segE | segF),        // 0
  (segB | segC),                                    // 1
  (segA | segB | segD | segE | segG),               // 2
  (segA | segB | segC | segD | segG),               // 3
  (segB | segC | segF | segG),                      // 4
  (segA | segC | segD | segF | segG),               // 5
  (segA | segC | segD | segE | segF | segG),        // 6
  (segA | segB | segC),                             // 7
  (segA | segB | segC | segD | segE | segF | segG), // 8
  (segA | segB | segC | segD | segF | segG)         // 9
};

// Special Characters
const byte charC = (segA | segD | segE | segF);
const byte charA = (segA | segB | segC | segE | segF | segG);
const byte charL = (segD | segE | segF);
const byte charF = (segA | segE | segF | segG); // "Fin"
const byte charDash = (segG); 
const byte blank = 0;

// --- VARIABLES ---
int minReadings[NUM_SENSORS];
int maxReadings[NUM_SENSORS];
int thresholds[NUM_SENSORS]; // Individual thresholds
bool isCalibrated = false;

// --- PROTOTYPES ---
void showPattern(byte pattern);
void displayDigit(int num);
int mapToSingleDigit(int rawValue);
void waitForStart();
void performCalibration();

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(dataPin, OUTPUT);
  pinMode(latchPin, OUTPUT);
  pinMode(clockPin, OUTPUT);

  // Initialize arrays
  for(int i=0; i<NUM_SENSORS; i++) {
    minReadings[i] = 1023; 
    maxReadings[i] = 0;    
  }

  Serial.begin(9600);
}

void loop() {
  if (!isCalibrated) {
    waitForStart(); // Blocks here until button press
    performCalibration();
    isCalibrated = true; 
  } else {
    // Line Following Logic will go here in next step
    // Just holding "F" for now to show we are done
    showPattern(charF); 
  }
}

// --- WAITING ANIMATION ---
void waitForStart() {
  Serial.println("Waiting for Start... (Displaying CAL)");
  
  // Pulse "C - A - L" until button is pressed
  while (digitalRead(buttonPin) == HIGH) {
    // Show 'C'
    showPattern(charC);
    delay(400); 
    if(digitalRead(buttonPin) == LOW) return;
    
    // Show 'A'
    showPattern(charA);
    delay(400);
    if(digitalRead(buttonPin) == LOW) return;

    // Show 'L'
    showPattern(charL);
    delay(400);
    if(digitalRead(buttonPin) == LOW) return;

    // Brief Blink (Pulse effect)
    showPattern(blank);
    delay(200);
    if(digitalRead(buttonPin) == LOW) return;
  }
  
  // Debounce after press
  delay(500); 
}

// --- CALIBRATION ROUTINE ---
void performCalibration() {
  Serial.println("Calibrating...");
  
  // 1. SCANNING: 5 Seconds
  // Show a "Dash" to indicate processing
  showPattern(charDash);
  
  unsigned long startTime = millis();
  while (millis() - startTime < 5000) {
    for (int i = 0; i < NUM_SENSORS; i++) {
      int val = analogRead(IR_PINS[i]);
      if (val < minReadings[i]) minReadings[i] = val;
      if (val > maxReadings[i]) maxReadings[i] = val;
    }
  }

  // 2. CALCULATE THRESHOLDS PER SENSOR
  for (int i = 0; i < NUM_SENSORS; i++) {
    thresholds[i] = (minReadings[i] + maxReadings[i]) / 2;
  }

  // 3. DISPLAY RESULTS SEQUENCE (Per Sensor)
  // Format: "S-ID" -> Low -> Thresh -> High
  for (int i = 0; i < NUM_SENSORS; i++) {
    
    // Blink Sensor ID (e.g., "1") rapidly to announce new sensor
    for(int k=0; k<3; k++) {
      displayDigit(i + 1); // Show 1, 2, 3, or 4
      delay(200);
      showPattern(blank);
      delay(100);
    }
    delay(500); // Pause before data

    // Show Low (Min)
    displayDigit(mapToSingleDigit(minReadings[i]));
    delay(1500);

    // Show Threshold
    displayDigit(mapToSingleDigit(thresholds[i]));
    delay(1500);

    // Show High (Max)
    displayDigit(mapToSingleDigit(maxReadings[i]));
    delay(1500);
    
    showPattern(blank); // Gap between sensors
    delay(1000);
  }

  // 4. FINISH
  Serial.println("Done. Fin.");
  
  // Blink "F" 3 times then stay solid
  for(int k=0; k<3; k++){
    showPattern(charF);
    delay(400);
    showPattern(blank);
    delay(200);
  }
  showPattern(charF); 
}

// --- HELPERS ---

void showPattern(byte pattern) {
  digitalWrite(latchPin, LOW);
  shiftOut(dataPin, clockPin, MSBFIRST, pattern);
  digitalWrite(latchPin, HIGH);
}

void displayDigit(int num) {
  if (num >= 0 && num <= 9) {
    showPattern(digitPatterns[num]);
  } else {
    showPattern(blank);
  }
}

int mapToSingleDigit(int rawValue) {
  // Requirement: 900-1023 -> 9, 800-899 -> 8...
  int mappedVal = rawValue / 100; 
  if (mappedVal > 9) mappedVal = 9; 
  return mappedVal;
}