//Bangbang best

#include <Arduino.h>

/* * LINE FOLLOWER - 4 SENSOR LOGIC
 * * SENSOR SETUP:
 * - Outer Left (A1)  & Outer Right (A3) -> Detect Turns (Sharp 90 deg)
 * - Center Left (A0) & Center Right (A2) -> Stabilize Line (Forward/Nudge)
 * * LOGIC PRIORITY:
 * 1. Outer Sensors (Turns) override Center Sensors.
 * 2. Center Sensors maintain straight path.
 */

// --- MOTOR PINS ---
const int enA = 5;  // Right Motor Speed
const int enB = 6;  // Left Motor Speed
const int in1 = 7, in2 = 8;   // Right Direction
const int in3 = 12, in4 = 13; // Left Direction

// --- SENSOR PINS ---
const int irMain   = A0; // Center Left (Stabilizer)
const int irLeft   = A1; // Outer Left  (Turn Trigger)
const int irAssist = A2; // Center Right (Stabilizer)
const int irRight  = A3; // Outer Right (Turn Trigger)

// --- CONFIGURATION ---
const int CRUISE_SPEED = 90; // Normal driving speed
const int TURN_SPEED   = 120; // Faster speed for sharp turns
const int NUDGE_SPEED  = 60;  // Slower speed for small corrections

// 1.0 = Full Speed. 0.9 = 90% Speed (Slows down LEFT motor)
const float LEFT_MOTOR_BIAS = 1.0; 

// Change to LOW if sensors output 0 on Black Line
const int LINE_DETECTED = HIGH; 

// ==========================================
//      ACTION FUNCTIONS
// ==========================================


void moveForward() {
  digitalWrite(in1, HIGH); digitalWrite(in2, LOW); // Right Fwd
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW); // Left Fwd

  analogWrite(enA, CRUISE_SPEED);
  analogWrite(enB, (int)(CRUISE_SPEED * LEFT_MOTOR_BIAS));
}

void turnLeftSharp() {
  // FIX: SPIN TURN (Right Fwd, Left BACK)
  // This prevents the "Anchor" effect where the robot gets stuck.
  
  digitalWrite(in1, HIGH); digitalWrite(in2, LOW);  // Right Fwd
  digitalWrite(in3, LOW);  digitalWrite(in4, HIGH); // Left BACK (Reversed)

  // Both motors need power to spin
  analogWrite(enA, TURN_SPEED); 
  analogWrite(enB, TURN_SPEED); 
}

void turnRightSharp() {
  // FIX: SPIN TURN (Right BACK, Left Fwd)
  
  digitalWrite(in1, LOW);  digitalWrite(in2, HIGH); // Right BACK (Reversed)
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW);  // Left Fwd

  // Both motors need power to spin
  analogWrite(enA, TURN_SPEED);
  analogWrite(enB, TURN_SPEED);
}

void nudgeLeft() {
  // Inner Sensor Correction: Soft Left
  digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW);

  analogWrite(enA, CRUISE_SPEED);
  // INCREASED from 40 to 60 to prevent stalling during nudges
  analogWrite(enB, 60); 
}

void nudgeRight() {
  // Inner Sensor Correction: Soft Right
  digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW);

  // INCREASED from 40 to 60 to prevent stalling during nudges
  analogWrite(enA, 60); 
  analogWrite(enB, (int)(CRUISE_SPEED * LEFT_MOTOR_BIAS));
}

void stopMotors() {
  digitalWrite(in1, LOW); digitalWrite(in2, LOW);
  digitalWrite(in3, LOW); digitalWrite(in4, LOW);
  analogWrite(enA, 0);
  analogWrite(enB, 0);
}

// ==========================================
//      MAIN SETUP AND LOOP
// ==========================================

void setup() {
  // Motors
  pinMode(enA, OUTPUT); pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT); pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT); pinMode(in4, OUTPUT);

  // Sensors
  pinMode(irMain, INPUT);
  pinMode(irLeft, INPUT);
  pinMode(irAssist, INPUT);
  pinMode(irRight, INPUT);

  Serial.begin(9600);
  Serial.println("4-Sensor Line Follower Start...");
  delay(2000); 
}

void loop() {
  // 1. Read All Sensors
  bool sLeftOuter  = (digitalRead(irLeft) == LINE_DETECTED);   // A1
  bool sRightOuter = (digitalRead(irRight) == LINE_DETECTED);  // A3
  bool sLeftInner  = (digitalRead(irMain) == LINE_DETECTED);   // A0
  bool sRightInner = (digitalRead(irAssist) == LINE_DETECTED); // A2

  // 2. LOGIC TREE (Priority: Outer -> Inner -> Default)

  // PRIORITY 1: SHARP TURNS (Outer Sensors)
  if (sLeftOuter) {
    turnRightSharp();
  }
  else if (sRightOuter) {
    turnLeftSharp();
  }
  
  // PRIORITY 2: STABILIZATION (Inner Sensors)
  else if (sLeftInner && sRightInner) {
    // Both inner sensors on line -> Perfect Center
    moveForward();
  }
  else if (sLeftInner && !sRightInner) {
    // Robot drifting right, inner left sees line -> Nudge Left
    nudgeLeft();
  }
  else if (!sLeftInner && sRightInner) {
    // Robot drifting left, inner right sees line -> Nudge Right
    nudgeRight();
  }

  else{

    stopMotors();
  }
  

}