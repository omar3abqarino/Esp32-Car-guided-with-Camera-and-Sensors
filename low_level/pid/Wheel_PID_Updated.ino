#include "PIDController.h"

PIDController wheelPID;

double actualRPM = 0.0;  // Replace with the RPM calculated by your encoder
double correction = 0.0;

const unsigned long pidIntervalMs = 100;  // 100 ms = 0.1 second
unsigned long previousPIDTime = 0;

void setup()
{
  Serial.begin(115200);

  PID_Init(&wheelPID,
           1.0, 0.1, 0.05,  // Kp, Ki, Kd (starting values)
           120.0,           // Target speed in RPM
           0.1,             // Sample time in seconds
           -100.0, 100.0,   // Output limits
           -500.0, 500.0);  // Integral limits

  // Set or update PID values using these functions:
  set_kp(&wheelPID, 1.0);
  set_ki(&wheelPID, 0.1);
  set_kd(&wheelPID, 0.05);
  set_target(&wheelPID, 120.0);
}

void loop()
{
  unsigned long currentTime = millis();

  // Update actualRPM here using your encoder code.
  // Example: actualRPM = Encoder_GetRPM();

  if (currentTime - previousPIDTime >= pidIntervalMs)
  {
    previousPIDTime = currentTime;

    correction = PID_Update(&wheelPID, actualRPM);

    Serial.print("Target RPM: ");
    Serial.print(wheelPID.targetRPM);
    Serial.print(" | Actual RPM: ");
    Serial.print(actualRPM);
    Serial.print(" | Correction: ");
    Serial.println(correction);

    // Send correction to the motor-control/PWM code here.
    // Correction is not automatically a PWM value.
  }
}
