#include <Arduino.h>

/*
 * --- BUTTON COUNTER (Pin 1 Version) ---
 * Input: Button on Pin 1 (TX).
 * Output: 7-Segment Display (via Shift Register).
 * NOTE: Serial Monitor is DISABLED because Pin 1 is used.
 */

// --- PINS ---
const int buttonPin = 10;  // Button on TX Pin
const int dataPin   = 2;  // Shift Register DS
const int latchPin  = 3;  // Shift Register ST_CP
const int clockPin  = 4;  // Shift Register SH_CP

// --- SEGMENT MAPPING (Adjust if numbers look wrong) ---
// Update these numbers based on your earlier tests
const byte segA  = 1 << 0; 
const byte segB  = 1 << 1; 
const byte segC  = 1 << 2; 
const byte segD  = 1 << 3; 
const byte segE  = 1 << 4; 
const byte segF  = 1 << 5; 
const byte segG  = 1 << 6; 
const byte segDP = 1 << 7; 

// --- DIGIT DEFINITIONS ---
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

// --- VARIABLES ---
int count = 0;
int lastButtonState = HIGH; 

void showNumber(int num) {
  digitalWrite(latchPin, LOW);
  shiftOut(dataPin, clockPin, MSBFIRST, digitPatterns[num]);
  digitalWrite(latchPin, HIGH);
}

void setup() {
  // NO Serial.begin() here! It would interfere with Pin 1.
  
  // Pin 1 Setup: INPUT_PULLUP
  // (Wire button between Pin 1 and GND)
  pinMode(buttonPin, INPUT_PULLUP);
  
  pinMode(dataPin, OUTPUT);
  pinMode(latchPin, OUTPUT);
  pinMode(clockPin, OUTPUT);
  
  showNumber(count);
}

void loop() {
  // 1. Read Pin 1
  int reading = digitalRead(buttonPin);

  // 2. Detect Click (HIGH -> LOW)
  if (reading == LOW && lastButtonState == HIGH) {
    
    count++;
    if (count > 9) count = 0;
    
    showNumber(count);
    
    // 3. Debounce Delay
    delay(200); 
  }

  lastButtonState = reading;
}