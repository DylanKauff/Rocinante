// Drivetrain: Motor + Encoder + Pid per wheel -> DiffDrive (speed, turn). The only way code moves the robot.
#pragma once
#include <Arduino.h>

// H-bridge motor (SN754410, EN tied to 5 V): PWM on in1 = forward, PWM on in2 = reverse.
struct Motor {
  int in1;     ///< H-bridge pin that drives forward (PWM). Wheel backwards? Swap in1/in2.
  int in2;     ///< H-bridge pin that drives reverse (PWM).
  int pwmHz;   ///< PWM frequency (Hz).

  int dir = 1;   // last direction commanded: +1 forward, -1 reverse (gives the encoder its sign)

  void begin();
  void set(float power);   // -1 full reverse, 0 stop, 1 full forward
};

// Wheel encoder: its own interrupt on each rising edge, counting into its own counter (nothing shared
// with the other encoder or the Vive). Sign comes from the motor's last direction.
struct Encoder {
  Motor& motor;             ///< Motor on the same wheel (gives the count its sign).
  int pin;                  ///< Encoder signal pin.
  unsigned long minGapUs;   ///< Ignore edges closer together than this (noise filter, us). Keep below the gap at top speed.

  volatile uint32_t ticks = 0;   // rising edges; only this encoder's interrupt writes it
  unsigned long lastEdgeUs = 0;  // only the interrupt uses it
  uint32_t lastTicks = 0;
  long total = 0, lastCount = 0;
  unsigned long lastTime = 0;

  void begin();                     // attach the interrupt
  long count();                     // total pulses since power-on (+ forward, - reverse)
  float speed();                    // counts/s since the last call; call from one place only
  static void onEdge(void* self);   // the interrupt handler
};

// PID speed controller: target vs measured (counts/s) -> motor power -1..1.
struct Pid {
  float kp;   ///< Proportional gain (power per count/s of error).
  float ki;   ///< Integral gain.
  float kd;   ///< Derivative gain.

  float integral = 0, prevError = 0;

  float update(float target, float measured, float dt);   // target 0 = stop and reset; dt in s
};

// Differential drive: (speed, turn) -> left/right wheel targets -> PID -> motors.
struct DiffDrive {
  Motor &leftMotor, &rightMotor;
  Encoder &leftEnc, &rightEnc;
  Pid &leftPid, &rightPid;
  unsigned long controlMs;   ///< PID runs every controlMs (ms).
  float accel;               ///< Wheel speed change limit, up AND down (counts/s per second). Lower = smoother. stop() skips it.

  float leftTarget = 0, rightTarget = 0;   // what set() asked for
  float leftRamp = 0, rightRamp = 0;       // targets the PID actually gets: slide toward leftTarget/rightTarget
  unsigned long lastControl = 0;

  void begin();                          // once in setup()
  void set(float speed, float turn);     // counts/s; turn + = left, - = right. Wheels slide there (accel)
  void stop();                           // safety stop: wheels to 0 at once, no ramp
  void update();                         // every loop(): PID step every controlMs
  long turnCounts();                     // rotation since power-on in encoder counts (+ = left)
};
