#include <Arduino.h>

/*
 * Motor Test (L298N) - All Directions
 * Wiring:
 * Motor A (Left):  IN1 -> 7,  IN2 -> 8,  ENA -> 9
 * Motor B (Right): IN3 -> 12, IN4 -> 13, ENB -> 10
 */

// --- USER SETTINGS ---
// Change this value (0 - 255) to adjust speed for everything
const int MOTOR_SPEED = 150; 

// --- PIN DEFINITIONS ---
const int enA = 9;   
const int enB = 10;  
const int in1 = 7;
const int in2 = 8;
const int in3 = 12;
const int in4 = 13;

void setup() {
  pinMode(enA, OUTPUT); pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT); pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT); pinMode(in4, OUTPUT);
  
  Serial.begin(9600);
  Serial.println("--- MOTOR TEST: All Directions ---");
}

// --- MOVEMENT FUNCTIONS ---

void moveForward() {
  Serial.println("Moving Forward");
  // Left Motor Forward
  digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
  analogWrite(enA, MOTOR_SPEED);
  // Right Motor Forward
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW);
  analogWrite(enB, MOTOR_SPEED);
}

void moveBackward() {
  Serial.println("Moving Backward");
  // Left Motor Backward
  digitalWrite(in1, LOW); digitalWrite(in2, HIGH);
  analogWrite(enA, MOTOR_SPEED);
  // Right Motor Backward
  digitalWrite(in3, LOW); digitalWrite(in4, HIGH);
  analogWrite(enB, MOTOR_SPEED);
}

void turnLeft() {
  Serial.println("Turning Left");
  // Left Motor Backward
  digitalWrite(in1, LOW); digitalWrite(in2, HIGH);
  analogWrite(enA, MOTOR_SPEED);
  // Right Motor Forward
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW);
  analogWrite(enB, MOTOR_SPEED);
}

void turnRight() {
  Serial.println("Turning Right");
  // Left Motor Forward
  digitalWrite(in1, HIGH); digitalWrite(in2, LOW);
  analogWrite(enA, MOTOR_SPEED);
  // Right Motor Backward
  digitalWrite(in3, LOW); digitalWrite(in4, HIGH);
  analogWrite(enB, MOTOR_SPEED);
}

void stopMotors() {
  Serial.println("Stopped");
  digitalWrite(in1, LOW); digitalWrite(in2, LOW);
  digitalWrite(in3, LOW); digitalWrite(in4, LOW);
  analogWrite(enA, 0);
  analogWrite(enB, 0);
}

void loop() {
  // Test Sequence
  moveForward();
  delay(1000);
  stopMotors();
  delay(500);

  moveBackward();
  delay(1000);
  stopMotors();
  delay(500);

  turnLeft();
  delay(1000);
  stopMotors();
  delay(500);

  turnRight();
  delay(1000);
  stopMotors();
  delay(2000); // Longer pause before restarting
}