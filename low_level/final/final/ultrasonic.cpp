#include "ultrasonic.h"

static constexpr float CM_PER_US = 0.0343f;
static constexpr float MIN_CM = 2.0f;

UltrasonicGroup::UltrasonicGroup(uint8_t trigPin, const uint8_t* echoPins,
                                 uint8_t count, float maxCm,
                                 unsigned long timeoutUs, unsigned long minIntervalMs)
    : trigPin_(trigPin), count_(count > 3 ? 3 : count), maxCm_(maxCm),
      timeoutUs_(timeoutUs), minIntervalMs_(minIntervalMs) {
  for (uint8_t i = 0; i < 3; i++) echoPins_[i] = 0;
  for (uint8_t i = 0; i < count_; i++) echoPins_[i] = echoPins[i];
  for (uint8_t i = 0; i < 3; i++) {
    filtered_[i] = maxCm_;
    for (uint8_t j = 0; j < 3; j++) hist_[i][j] = maxCm_;
  }
}

void UltrasonicGroup::init() {
  pinMode(trigPin_, OUTPUT);
  digitalWrite(trigPin_, LOW);
  for (uint8_t i = 0; i < count_; i++) pinMode(echoPins_[i], INPUT);
}

bool UltrasonicGroup::update() {
  if (primed_ && (millis() - lastPingMs_) < minIntervalMs_) return false;

  uint8_t state[3] = {0, 0, 0};              // 0 = wait rise, 1 = wait fall, 2 = done
  unsigned long rise[3] = {0, 0, 0}, dur[3] = {0, 0, 0};

  digitalWrite(trigPin_, LOW);  delayMicroseconds(2);
  digitalWrite(trigPin_, HIGH); delayMicroseconds(10);
  digitalWrite(trigPin_, LOW);

  unsigned long start = micros();
  uint8_t done = 0;
  while (done < count_ && (micros() - start) < timeoutUs_) {
    unsigned long now = micros();
    for (uint8_t i = 0; i < count_; i++) {
      if (state[i] == 2) continue;
      bool level = digitalRead(echoPins_[i]);
      if (state[i] == 0 && level)       { state[i] = 1; rise[i] = now; }
      else if (state[i] == 1 && !level) { state[i] = 2; dur[i] = now - rise[i]; done++; }
    }
  }

  for (uint8_t i = 0; i < count_; i++) {
    // float cm = maxCm_;
    if (state[i] == 2) {
      cm = dur[i] * CM_PER_US * 0.5f;
      // if (cm < MIN_CM || cm > maxCm_) cm = maxCm_;
    }
    hist_[i][histIdx_[i]] = cm;
    histIdx_[i] = (histIdx_[i] + 1) % 3;
    float a = hist_[i][0], b = hist_[i][1], c = hist_[i][2];
    filtered_[i] = max(min(a, b), min(max(a, b), c));   // median of 3
  }

  lastPingMs_ = millis();
  primed_ = true;
  return true;
}

float UltrasonicGroup::getCM(uint8_t idx) const {
  return (idx < count_) ? filtered_[idx] : maxCm_;
}