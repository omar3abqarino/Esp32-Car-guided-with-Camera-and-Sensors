#include "pid_drive.h"

void WallPid::reset() { error_ = prevError_ = integral_ = 0; first_ = true; }

DriveCommand WallPid::update(float rightCm, float leftCm, float frontCm) {
  DriveCommand cmd{0, 0, false};

  // With only 2 sensors, frontCm is maxCm so this never triggers
  if (frontCm < cfg.frontStopCm) { cmd.stop = true; return cmd; }

  bool haveR = rightCm < cfg.noWallCm;
  bool haveL = leftCm  < cfg.noWallCm;

  float error = 0;   // positive = too close to right, steer left
  if (haveL && haveR)  error = leftCm - rightCm;                       // center
  else if (haveR)      error = 2.0f * (cfg.sideTargetCm - rightCm);    // follow right wall
  else if (haveL)      error = 2.0f * (leftCm - cfg.sideTargetCm);     // follow left wall
  else                 { integral_ = 0; first_ = true; }               // no walls: go straight
  error_ = error;

  unsigned long now = millis();
  float dt = first_ ? 0.0f : (now - prevMs_) / 1000.0f;
  prevMs_ = now;

  float derivative = 0;
  if (!first_ && dt > 0.0f) {
    derivative = (error - prevError_) / dt;
    integral_ = constrain(integral_ + error * dt, -50.0f, 50.0f);
  }
  if (haveL || haveR) { prevError_ = error; first_ = false; }

  float corr = cfg.Kp * error + cfg.Ki * integral_ + cfg.Kd * derivative;
  corr = constrain(corr, -cfg.maxCorrection, cfg.maxCorrection);

  cmd.left  = constrain((int)(cfg.baseSpeed - corr), 0, 255);
  cmd.right = constrain((int)(cfg.baseSpeed + corr), 0, 255);
  return cmd;
}