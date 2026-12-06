#include "PIDController.h"

static double clampValue(double value, double minValue, double maxValue)
{
  if (value > maxValue) return maxValue;
  if (value < minValue) return minValue;
  return value;
}

void PID_Init(PIDController *pid,
              double kp, double ki, double kd,
              double sampleTime,
              double outputMin, double outputMax,
              double integralMin, double integralMax)
{
  if (pid == nullptr) return;

  pid->kp = kp;
  pid->ki = ki;
  pid->kd = kd;

  pid->sampleTime = sampleTime;

  pid->outputMin = outputMin;
  pid->outputMax = outputMax;

  pid->integralMin = integralMin;
  pid->integralMax = integralMax;

  pid->integral = 0.0;
  pid->previousMeasurement = 0.0;
  pid->firstRun = true;
}

double PID_Update(PIDController *pid,
                  double targetRPM,
                  double actualRPM)
{
  if (pid == nullptr || pid->sampleTime <= 0.0)
    return 0.0;

  double error = targetRPM - actualRPM;
  double derivative;

  if (pid->firstRun)
  {
    derivative = 0.0;
    pid->firstRun = false;
  }
  else
  {
    derivative = -(actualRPM - pid->previousMeasurement)
                 / pid->sampleTime;
  }

  double newIntegral = pid->integral + error * pid->sampleTime;

  newIntegral = clampValue(newIntegral,
                           pid->integralMin,
                           pid->integralMax);

  double output = (pid->kp * error)
                + (pid->ki * newIntegral)
                + (pid->kd * derivative);

  // Basic anti-windup protection.
  if ((output >= pid->outputMin && output <= pid->outputMax) ||
      (output > pid->outputMax && error < 0.0) ||
      (output < pid->outputMin && error > 0.0))
  {
    pid->integral = newIntegral;
  }

  output = (pid->kp * error)
         + (pid->ki * pid->integral)
         + (pid->kd * derivative);

  pid->previousMeasurement = actualRPM;

  return clampValue(output, pid->outputMin, pid->outputMax);
}

void PID_Reset(PIDController *pid)
{
  if (pid == nullptr) return;

  pid->integral = 0.0;
  pid->previousMeasurement = 0.0;
  pid->firstRun = true;
}
