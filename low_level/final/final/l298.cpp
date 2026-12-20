#include "l298.h"
#include "motors_config.h"

void L298::init(uint8_t in1, uint8_t in2, uint8_t ch1, uint8_t ch2) {
  pin_[0] = in1; pin_[1] = in2;
  ch_[0]  = ch1; ch_[1]  = ch2;
  for (uint8_t i = 0; i < 2; i++) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttachChannel(pin_[i], MOTOR_PWM_HZ, 8, ch_[i]);
#else
    ledcSetup(ch_[i], MOTOR_PWM_HZ, 8);
    ledcAttachPin(pin_[i], ch_[i]);
#endif
    pwm(i, 0);
  }
}

void L298::pwm(uint8_t which, uint8_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(pin_[which], duty);     // core 3.x writes by pin
#else
  ledcWrite(ch_[which], duty);      // core 2.x writes by channel
#endif
}

void L298::move(float speed) {
  int s = (int)constrain(speed, -255.0f, 255.0f);
  if (s > 0)      { pwm(0, 0); pwm(1, s);  }
  else if (s < 0) { pwm(1, 0); pwm(0, -s); }
  else            { stop(); }
}

void L298::stop() { pwm(0, 0); pwm(1, 0); }