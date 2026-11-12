// Autonomous match plan as a state machine: find cube -> grab -> go to live goal -> score.
// TODO:
//  - Each state: read sensors, call diffDriveSet(), switch state when done (or timed out).
//  - Live goal from beaconFrequency(): 25 Hz = elevated low goal, 662 Hz = ramp-top goal.
//  - Match start = 30 s autonomous, NO WiFi commands (R26); no packets for 3 s = shielded (R28).

#include <Arduino.h>
#include "behaviors/autonomous.h"
#include "drivetrain/diff_drive.h"
#include "sensors/beacon.h"

/// Steps of the match plan.
enum State {
  /// Not running.
  IDLE,
  /// Drive/turn until a cube is detected.
  FIND_CUBE,
  /// Drive into the cube / run the scoop or lift.
  GRAB_CUBE,
  /// Head to the live goal on the opponent's side.
  GO_TO_GOAL,
  /// Deliver the cube, back out.
  SCORE,
};

/// Current step.
static State state = IDLE;
/// millis() when the current step began (for timeouts).
static unsigned long stateStart = 0;

/// Switch to a new step and restart its timer.
static void enterState(State s) {
  state = s;
  stateStart = millis();
}

void autonomousStart() {
  enterState(FIND_CUBE);
}

void autonomousStop() {
  enterState(IDLE);
  diffDriveStop();
}

bool autonomousRunning() {
  return state != IDLE;
}

void autonomousUpdate() {
  switch (state) {
    case IDLE:       break;
    case FIND_CUBE:  /* TODO */ break;
    case GRAB_CUBE:  /* TODO */ break;
    case GO_TO_GOAL: /* TODO */ break;
    case SCORE:      /* TODO */ break;
  }
}
