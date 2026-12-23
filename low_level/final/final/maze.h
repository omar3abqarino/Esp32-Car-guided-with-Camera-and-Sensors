#pragma once
#include <Arduino.h>
#include "pid_drive.h"   // for DriveCommand

enum MazeState : uint8_t { M_FOLLOW, M_ADVANCE, M_TURN, M_EXIT };

struct MazeConfig {
  bool  rightHand     = true;   // false = left-hand rule
  float openCm        = 40;     // side reading above this = opening (keep <= pid noWallCm)
  float frontBlockCm  = 15;     // front reading below this = wall ahead
  int   turnSpeed     = 170;    // pivot PWM (must be above the motors' stall PWM)
  int   creepSpeed    = 110;    // straight speed while advancing/exiting
  unsigned long advanceMs = 350;   // CALIBRATE
  unsigned long turn90Ms  = 450;   // CALIBRATE
  unsigned long exitMs    = 500;   // CALIBRATE
  uint8_t openDebounce    = 2;     // fresh sonar readings needed to confirm an opening
};

class MazeSolver {
public:
  MazeConfig cfg;

  MazeState state() const { return state_; }
  void reset() { state_ = M_FOLLOW; openCount_ = 0; }

  // r, l, f in cm. fresh = sonar.update() returned true this pass.
  DriveCommand update(float r, float l, float f, bool visionWall,
                      const DriveCommand& pidCmd, bool fresh) {
    unsigned long now = millis();
    float dir = cfg.rightHand ? 1.0f : -1.0f;               // +1 = wall on right
    bool wallSideOpen  = (cfg.rightHand ? r : l) > cfg.openCm;
    bool otherSideOpen = (cfg.rightHand ? l : r) > cfg.openCm;
    bool frontBlocked  = (f < cfg.frontBlockCm) || visionWall;

    switch (state_) {
      case M_FOLLOW:
        if (fresh) openCount_ = wallSideOpen ? openCount_ + 1 : 0;
        if (openCount_ >= cfg.openDebounce) {                // opening on the wall side
          turnDir_ = dir; turnMs_ = cfg.turn90Ms;
          enter(M_ADVANCE, now);
          return straight(cfg.creepSpeed);
        }
        if (frontBlocked) {
          if (otherSideOpen) { turnDir_ = -dir; turnMs_ = cfg.turn90Ms; }      // corner
          else               { turnDir_ =  dir; turnMs_ = 2 * cfg.turn90Ms; }  // dead end
          enter(M_TURN, now);
          return pivot();
        }
        return pidCmd;

      case M_ADVANCE:
        if (now - t0_ >= cfg.advanceMs || frontBlocked) { enter(M_TURN, now); return pivot(); }
        return straight(cfg.creepSpeed);

      case M_TURN:
        if (now - t0_ >= turnMs_) { enter(M_EXIT, now); return straight(cfg.creepSpeed); }
        return pivot();

      case M_EXIT:
        if (now - t0_ >= cfg.exitMs || frontBlocked) { enter(M_FOLLOW, now); openCount_ = 0; }
        return straight(cfg.creepSpeed);
    }
    return DriveCommand{0, 0, true};
  }

private:
  MazeState state_ = M_FOLLOW;
  uint8_t openCount_ = 0;
  float turnDir_ = 1;
  unsigned long t0_ = 0, turnMs_ = 0;

  void enter(MazeState s, unsigned long now) { state_ = s; t0_ = now; }
  DriveCommand straight(int s) { return DriveCommand{s, s, false}; }
  DriveCommand pivot() {   // +1 = clockwise (right turn): left forward, right backward
    int v = (int)(turnDir_ * cfg.turnSpeed);
    return DriveCommand{v, -v, false};
  }
};