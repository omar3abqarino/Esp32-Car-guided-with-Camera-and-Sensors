/*
 * Project: ESP32 Car - Ultrasonic Sensor Test & Integration Sketch
 * File: ultrasonic.ino
 * Purpose: Initializes the front and rear HC-SR04 sensors via ultrasonic.h
 *          and prints their independent distance readings to the Serial Monitor.
 */

#include "ultrasonic.h"

void setup() {
  // Start Serial communication at 115200 baud (standard for ESP32)
  Serial.begin(115200);
  delay(500);

  // Configure TRIG (OUTPUT) and ECHO (INPUT) pins for both sensors
  initUltrasonic();

  Serial.println("Front and Rear Ultrasonic Sensors Ready.");
}

void loop() {
  // Read each sensor independently (returns distance in cm, or NO_OBSTACLE = -1.0)
  float frontCm = readFrontDistanceCm();
  float rearCm  = readRearDistanceCm();

  // Display front sensor distance
  Serial.print("Front: ");
  if (frontCm == NO_OBSTACLE) {
    Serial.print("Clear");
  } else {
    Serial.print(frontCm, 1);
    Serial.print(" cm");
  }

  // Display rear sensor distance
  Serial.print("  |  Rear: ");
  if (rearCm == NO_OBSTACLE) {
    Serial.print("Clear");
  } else {
    Serial.print(rearCm, 1);
    Serial.print(" cm");
  }

  Serial.println();

  // Short delay for readable Serial Monitor output during testing
  delay(60);
}