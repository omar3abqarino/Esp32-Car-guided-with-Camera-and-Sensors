#pragma once
#include <Arduino.h>

struct PidConfig {
  float Kp = 2.0f, Ki = 0.0f, Kd = 0.3f;
  int   baseSpeed     = 150;    // 0-255
  float maxCorrection = 80.0f;
  float sideTargetCm  = 15.0f;  // used when only one wall is visible
  float noWallCm      = 45.0f;  // reading above this = no wall
  float frontStopCm   = 12.0f;
};

struct DriveCommand { int left; int right; bool stop; };

class WallPid {
public:
  DriveCommand update(float rightCm, float leftCm, float frontCm);
  void reset();
  float lastError() const { return error_; }
  PidConfig cfg;

private:
  float error_ = 0, prevError_ = 0, integral_ = 0;
  unsigned long prevMs_ = 0;
  bool first_ = true;
};