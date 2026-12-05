#include "Ultrasonic.h"

// ============================================================================
// PRIVATE CONSTANTS & STRUCTURES (Hidden from other branches)
// ============================================================================
static const float SOUND_SPEED_CM_US        = 0.0343; // 343 m/s = 0.0343 cm/us
static const unsigned long ECHO_TIMEOUT     = 25000;  // 25 ms max wait (~428 cm)
static const float MIN_VALID_DISTANCE_CM    = 2.0;    // HC-SR04 blind zone (< 2 cm)
static const float MAX_VALID_DISTANCE_CM    = 400.0;  // HC-SR04 max range (> 400 cm)
static const unsigned long CROSSTALK_GAP_MS = 15;     // Min gap between sensor pings

struct UltrasonicSensor {
  uint8_t trigPin;
  uint8_t echoPin;
};

// Pin pairings kept private to this module
static const UltrasonicSensor frontSensor = {FRONT_TRIG_PIN, FRONT_ECHO_PIN};
static const UltrasonicSensor rearSensor  = {REAR_TRIG_PIN,  REAR_ECHO_PIN};

// Tracks when the last ultrasonic burst finished to prevent echo interference
static unsigned long lastPingTimestampMs = 0;

// ============================================================================
// PRIVATE HELPER FUNCTIONS
// ============================================================================

/**
 * Ensures at least 15 ms has passed since the previous ultrasonic ping so
 * leftover sound waves from one sensor do not trigger false readings on the other.
 */
static void waitForEchoesToFade() {
  if (lastPingTimestampMs == 0) return;

  unsigned long elapsedMs = millis() - lastPingTimestampMs;
  if (elapsedMs < CROSSTALK_GAP_MS) {
    delay(CROSSTALK_GAP_MS - elapsedMs);
  }
}

/**
 * Sends a single 10 us trigger pulse to one sensor and converts the echo
 * duration into centimeters. Returns NO_OBSTACLE (-1.0) if out of range.
 */
static float measureSinglePingCm(const UltrasonicSensor &sensor) {
  // 1. Pull TRIG LOW first to guarantee a clean rising edge
  digitalWrite(sensor.trigPin, LOW);
  delayMicroseconds(2);

  // 2. Send a 10-microsecond HIGH pulse to emit the 40 kHz ultrasonic burst
  digitalWrite(sensor.trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(sensor.trigPin, LOW);

  // 3. Measure how long ECHO stays HIGH (round-trip time in microseconds)
  unsigned long durationUs = pulseIn(sensor.echoPin, HIGH, ECHO_TIMEOUT);

  // 4. A return of 0 means pulseIn() timed out (nothing within range)
  if (durationUs == 0) {
    return NO_OBSTACLE;
  }

  // 5. Convert round-trip time to one-way distance in cm
  float distanceCm = (durationUs * SOUND_SPEED_CM_US) / 2.0;

  // 6. Reject values outside the sensor's physical accuracy limits
  if (distanceCm < MIN_VALID_DISTANCE_CM || distanceCm > MAX_VALID_DISTANCE_CM) {
    return NO_OBSTACLE;
  }

  return distanceCm;
}

/**
 * Takes 3 rapid pings from a single sensor and returns the median (middle)
 * value to filter out sudden acoustic reflections or motor vibrations.
 */
static float readMedianDistanceCm(const UltrasonicSensor &sensor) {
  waitForEchoesToFade();

  float samples[3];
  for (int i = 0; i < 3; i++) {
    samples[i] = measureSinglePingCm(sensor);
    delayMicroseconds(500); // Brief settle pause between samples
  }

  // Record finish time for cross-talk protection
  lastPingTimestampMs = millis();

  // Sort the 3 samples in ascending order to isolate the median at index 1
  if (samples[0] > samples[1]) { float t = samples[0]; samples[0] = samples[1]; samples[1] = t; }
  if (samples[1] > samples[2]) { float t = samples[1]; samples[1] = samples[2]; samples[2] = t; }
  if (samples[0] > samples[1]) { float t = samples[0]; samples[0] = samples[1]; samples[1] = t; }

  return samples[1];
}

// ============================================================================
// PUBLIC MODULE FUNCTIONS
// ============================================================================

void initUltrasonic() {
  pinMode(frontSensor.trigPin, OUTPUT);
  pinMode(frontSensor.echoPin, INPUT);
  digitalWrite(frontSensor.trigPin, LOW);

  pinMode(rearSensor.trigPin, OUTPUT);
  pinMode(rearSensor.echoPin, INPUT);
  digitalWrite(rearSensor.trigPin, LOW);
}

float readFrontDistanceCm() {
  return readMedianDistanceCm(frontSensor);
}

float readRearDistanceCm() {
  return readMedianDistanceCm(rearSensor);
}