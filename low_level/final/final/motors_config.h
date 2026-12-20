#pragma once

// Left side (both left motors in parallel on one L298N channel)
#define LEFT_IN1   2
#define LEFT_IN2   4
// Right side (both right motors in parallel on the other channel)
#define RIGHT_IN1  33
#define RIGHT_IN2  12   // if the board won't boot, move to GPIO 1 or 3 (and lose Serial)

// LEDC channels. DO NOT use 0 or 1: the camera clock lives on channel 0 / timer 0.
#define LEFT_CH1   2
#define LEFT_CH2   3
#define RIGHT_CH1  4
#define RIGHT_CH2  5

#define MOTOR_PWM_HZ 5000