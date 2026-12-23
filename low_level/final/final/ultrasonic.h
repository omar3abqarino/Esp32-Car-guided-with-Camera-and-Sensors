#pragma once
#include <Arduino.h>

enum UsIndex : uint8_t { US_RIGHT = 0, US_LEFT = 1, US_FRONT = 2 };

class UltrasonicGroup {
public:
  // One shared trigger, 2 or 3 echo pins (order: right, left, front)
  UltrasonicGroup(uint8_t trigPin, const uint8_t* echoPins, uint8_t count,
                  float maxCm = 2000.0f, unsigned long timeoutUs = 20000,
                  unsigned long minIntervalMs = 40);

  void init();
  bool update();                  // pings if interval passed; true = fresh data
  float getCM(uint8_t idx) const; // median of last 3; maxCm if no echo or no such sensor

private:
  uint8_t trigPin_, echoPins_[3], count_;
  float maxCm_;
  unsigned long timeoutUs_, minIntervalMs_, lastPingMs_ = 0;
  bool primed_ = false;
  float hist_[3][3];
  uint8_t histIdx_[3] = {0, 0, 0};
  float filtered_[3];
};