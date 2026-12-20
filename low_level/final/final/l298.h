#pragma once
#include <Arduino.h>

class L298 {
public:
  void init(uint8_t in1, uint8_t in2, uint8_t ch1, uint8_t ch2);
  void move(float speed);   // -255..255, positive = forward
  void stop();

private:
  void pwm(uint8_t which, uint8_t duty);   // which: 0 = IN1, 1 = IN2
  uint8_t pin_[2] = {0, 0};
  uint8_t ch_[2]  = {0, 0};
};