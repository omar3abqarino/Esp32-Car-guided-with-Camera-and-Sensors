#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

struct PIDController
{
  double kp;
  double ki;
  double kd;

  double sampleTime;

  double outputMin;
  double outputMax;

  double integralMin;
  double integralMax;

  double integral;
  double previousMeasurement;
  bool firstRun;
};

void PID_Init(PIDController *pid,
              double kp, double ki, double kd,
              double sampleTime,
              double outputMin, double outputMax,
              double integralMin, double integralMax);

double PID_Update(PIDController *pid,
                  double targetRPM,
                  double actualRPM);

void PID_Reset(PIDController *pid);

#endif
