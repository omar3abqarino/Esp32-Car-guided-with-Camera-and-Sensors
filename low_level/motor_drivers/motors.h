#ifndef MOTORS_H
#define MOTORS_H
#include"Arduino.h"
//left motor may changed//
const int in1=26;
const int in2=27;
const int ena=14;
//right motor may be changed//
const int in3=25;
const int in4=33;
const int enb=32;

//speed stats//
const int pwmFreq=4000;
const int pwmRes=8;

//pwm channels//
const int leftchannel=0;
const int rightchannel=1;

//functions declarations//
void initMotors();
void goAhead(int speed=180);
void goBack(int speed=180);
void goLeft(int speed=180);
void goRight(int speed=180);
void stopMotors();
#endif