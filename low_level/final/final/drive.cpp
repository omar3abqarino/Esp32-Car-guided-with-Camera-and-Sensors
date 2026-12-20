#include "drive.h"
#include "motors_config.h"

void Drive::init() {
  left_.init(LEFT_IN1,  LEFT_IN2,  LEFT_CH1,  LEFT_CH2);
  right_.init(RIGHT_IN1, RIGHT_IN2, RIGHT_CH1, RIGHT_CH2);
}

void Drive::set(float left, float right) { left_.move(left); right_.move(right); }
void Drive::stop() { left_.stop(); right_.stop(); }