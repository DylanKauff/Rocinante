// Autonomous state machine for SportsBall: find cube -> grab -> score in the live goal.
// TODO:
//  - Each state: read sensors, call diffDriveSet(), and switch state when its job is done (or times out).
//  - Pick the goal from beaconFrequency(): 25 Hz = elevated low goal live, 662 Hz = ramp-top goal live.
//  - Match start = 30 s autonomous with NO WiFi commands (R26); no packets for 3 s = shielded (R28).

#include <Arduino.h>
#include "behaviors/autonomous.h"
#include "drivetrain/diff_drive.h"
#include "sensors/beacon.h"

enum State {
  IDLE,           // not running
  FIND_CUBE,      // drive/turn until a cube is detected
  GRAB_CUBE,      // drive into it / run the scoop or lift
  GO_TO_GOAL,     // head to the live goal on the opponent's side
  SCORE,          // deliver the cube, back out
};

static State state = IDLE;
static unsigned long stateStart = 0;   // millis() when we entered the current state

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
