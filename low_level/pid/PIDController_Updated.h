#ifndef PID_CONTROLLER_H
#define PID_CONTROLLER_H

struct PIDController
{
  double kp, ki, kd;
  double targetRPM;
  double sampleTime;
  double outputMin, outputMax;
  double integralMin, integralMax;
  double integral;
  double previousMeasurement;
  bool firstRun;
};

void PID_Init(PIDController *pid,
              double kp, double ki, double kd,
              double targetRPM, double sampleTime,
              double outputMin, double outputMax,
              double integralMin, double integralMax);

void set_kp(PIDController *pid, double value);
void set_ki(PIDController *pid, double value);
void set_kd(PIDController *pid, double value);
void set_target(PIDController *pid, double targetRPM);

double PID_Update(PIDController *pid, double actualRPM);
void PID_Reset(PIDController *pid);

#endif
