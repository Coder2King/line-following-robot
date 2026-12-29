#include <Arduino.h>

/*
 * Ultrasonic Sensor Test
 * Wiring:
 * - Trig -> A4
 * - Echo -> A5
 */

const int trigPin = A4; // Changed to A4
const int echoPin = A5; // Changed to A5

void setup() {
  Serial.begin(9600);
  
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  
  Serial.println("--- Ultrasonic Test (Pins A4, A5) ---");
}

void loop() {
  // 1. Clear Trig
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  
  // 2. Send Pulse
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  // 3. Read Echo
  long duration = pulseIn(echoPin, HIGH);
  
  // 4. Calculate Distance
  // Distance = (Time x Speed of Sound) / 2
  // Speed of Sound ~ 0.0343 cm/us
  float distance = duration * 0.0343 / 2;
  
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");
  
  delay(500);
}