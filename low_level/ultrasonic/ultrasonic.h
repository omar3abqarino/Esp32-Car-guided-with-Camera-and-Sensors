#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include <Arduino.h>

// ============================================================================
// PIN DEFINITIONS
// ============================================================================
#define FRONT_TRIG_PIN 18
#define FRONT_ECHO_PIN 19  // Use a 1k/2k voltage divider if HC-SR04 runs on 5V

#define REAR_TRIG_PIN  25
#define REAR_ECHO_PIN  26  // Use a 1k/2k voltage divider if HC-SR04 runs on 5V

// ============================================================================
// PUBLIC CONSTANTS
// ============================================================================
// Returned when no object is detected within valid range (2 cm to 400 cm).
// Decision-making code should check: if (distance == NO_OBSTACLE) { /* clear */ }
const float NO_OBSTACLE = -1.0;

// ============================================================================
// PUBLIC FUNCTIONS
// ============================================================================
// Configures GPIO pins for both sensors (call once in main setup())
void initUltrasonic();

// Reads ONLY the front sensor and returns filtered distance in cm (or NO_OBSTACLE)
float readFrontDistanceCm();

// Reads ONLY the rear sensor and returns filtered distance in cm (or NO_OBSTACLE)
float readRearDistanceCm();

#endif