#include "motor_driver.h"

class L298:MotorDriver
{
    private:
        uint8_t EN;
        uint8_t IN1;
        uint8_t IN2;

    public:
        L298();
        void init(uint8_t EN,uint8_t IN1,uint8_t IN2);
        void move(float speed);
        void stop();
};
