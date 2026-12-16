#include "motors.h"
 
 void setup() { 
  initMotors();
 }

void loop() {
  //go ahead//
  goAhead(180);
  delay(2000);

  //to right//
  goRight(180);
  delay(1000);

  //to left//
  goLeft(180);
  delay(1000);

  //backwards//
  goBack(180);
  delay(2000);

  stopMotors();
  delay(2000);
}
