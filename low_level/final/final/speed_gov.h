#pragma once
#include <Arduino.h>

struct SpeedConfig {
  int   maxPwm  = 170;   // cruise speed when the way ahead is clear
  int   minPwm  = 100;   // crawl speed (keep above the TT motors' stall PWM, ~80)
  float nearCm  = 20;    // front sonar at/below this -> minPwm
  float farCm   = 60;    // front sonar at/above this -> maxPwm
  float camClear = 5;    // front_diff at/below this = camera says clear   (PLACEHOLDER, calibrate)
  float camClose = 40;   // front_diff at/above this = camera says wall    (PLACEHOLDER, calibrate)
  float upAlpha   = 0.15f;  // speeding up is gradual
  float downAlpha = 0.6f;   // slowing down is quick
};

class SpeedGovernor {
public:
  SpeedConfig cfg;

  // frontCm: filtered front sonar (maxCm means no echo). camDiff/camValid from MazeVisionResult.
  int update(float frontCm, float sonarMaxCm, float camDiff, bool camValid) {
    bool sonarHasEcho = frontCm < sonarMaxCm - 0.5f;
    float t;
    if (sonarHasEcho) {
      t = frac(frontCm, cfg.nearCm, cfg.farCm);                 // sonar decides alone
    } else if (camValid) {
      t = 1.0f - frac(camDiff, cfg.camClear, cfg.camClose);     // camera fallback
    } else {
      t = 0.5f;                                                 // blind: moderate speed
    }
    float target = cfg.minPwm + t * (cfg.maxPwm - cfg.minPwm);
    float a = (target < speed_) ? cfg.downAlpha : cfg.upAlpha;
    speed_ += a * (target - speed_);
    return (int)speed_;
  }

private:
  float speed_ = 100;
  static float frac(float v, float lo, float hi) {
    return constrain((v - lo) / (hi - lo), 0.0f, 1.0f);
  }
};