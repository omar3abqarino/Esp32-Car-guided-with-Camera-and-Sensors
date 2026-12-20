#pragma once
#include "l298.h"

class Drive {
public:
  void init();
  void set(float left, float right);   // -255..255, each value drives that side's two motors
  void stop();

private:
  L298 left_, right_;
};