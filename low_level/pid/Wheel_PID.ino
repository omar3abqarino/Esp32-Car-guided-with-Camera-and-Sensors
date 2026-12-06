#include "PIDController.h"

/*
  ESP32 wheel speed PID example

  Replace actualRPM with the RPM value calculated by your encoder code.
  PID_Update() returns a correction value; another part of the project
  must apply it to the motor command or PWM.
*/

PIDController wheelPID;

const double targetRPM = 120.0;
double actualRPM = 0.0;       // Replace with the encoder's computed RPM
double correction = 0.0;

const unsigned long pidIntervalMs = 100;  // 0.1 second
unsigned long previousPIDTime = 0;

void setup()
{
  Serial.begin(115200);

  PID_Init(&wheelPID,
           1.0,       // Kp - starting test value
           0.1,       // Ki - starting test value
           0.05,      // Kd - starting test value
           0.1,       // Sample time in seconds
           -100.0,    // Minimum correction
           100.0,     // Maximum correction
           -500.0,    // Minimum integral
           500.0);    // Maximum integral
}

void loop()
{
  unsigned long currentTime = millis();

  /*
    Update actualRPM here using the encoder module.
    Example:
    actualRPM = Encoder_GetRPM();
  */

  if (currentTime - previousPIDTime >= pidIntervalMs)
  {
    previousPIDTime = currentTime;

    correction = PID_Update(&wheelPID, targetRPM, actualRPM);

    Serial.print("Target RPM: ");
    Serial.print(targetRPM);

    Serial.print(" | Actual RPM: ");
    Serial.print(actualRPM);

    Serial.print(" | Correction: ");
    Serial.println(correction);

    /*
      Send correction to the motor-control code here.
      The correction is NOT automatically a PWM value.
    */
  }
}
