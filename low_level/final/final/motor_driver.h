#ifndef MOTOR_DRIVER_H
#define MOTOR_DRIVER_H 


#include <Arduino.h>

class MotorDriver{
    public:
        virtual void move(float speed) = 0;
        virtual void stop() = 0;
};

#endif
