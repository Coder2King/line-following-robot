#include <Arduino.h>

/*
 * 4-Channel IR Sensor Test
 * Wiring:
 * - Outer Left:  A0
 * - Inner Left:  A1
 * - Inner Right: A2
 * - Outer Right: A3
 */

// Pin Definitions
const int irOuterLeft = A0;
const int irInnerLeft = A1;
const int irInnerRight = A2;
const int irOuterRight = A3;

void setup() {
  Serial.begin(9600);
  
  // Set pins as Input
  pinMode(irOuterLeft, INPUT);
  pinMode(irInnerLeft, INPUT);
  pinMode(irInnerRight, INPUT);
  pinMode(irOuterRight, INPUT);

  Serial.println("--- 4-Channel IR Sensor Test (A0-A3) ---");
  Serial.println("Wait for sensor initialization...");
  delay(1000);
}

void loop() {
  // 1. Read all 4 sensors
  int valOL = analogRead(irOuterLeft);
  int valIL = analogRead(irInnerLeft);
  int valIR = analogRead(irInnerRight);
  int valOR = analogRead(irOuterRight);
  
  // 2. Print values in a clean line
  Serial.print("Out-Left (A0): ");
  Serial.print(valOL);
  Serial.print("\t | In-Left (A1): ");
  Serial.print(valIL);
  Serial.print("\t | In-Right (A2): ");
  Serial.print(valIR);
  Serial.print("\t | Out-Right (A3): ");
  Serial.println(valOR);
  
  delay(200); // Wait 0.2 seconds
}