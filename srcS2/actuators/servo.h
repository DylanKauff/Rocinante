// Servos: ServoMotor (any hobby servo) + ServoSweep (swings one back and forth).
#pragma once

// Generic servo: angle -> pulse width (us) -> PWM duty. One per servo. Mirrored? Swap minUs/maxUs.
struct ServoMotor {
  int pin;        ///< Servo signal pin.
  int rangeDeg;   ///< Full travel (deg).
  int minUs;      ///< Pulse width (us) at 0 deg.
  int maxUs;      ///< Pulse width (us) at rangeDeg.
  int freqHz;     ///< PWM frequency (Hz), usually 50.

  int angle = rangeDeg / 2;   // last angle commanded

  void begin();              // once in setup(): start PWM, point at center
  void setAngle(int deg);    // clamped to 0..rangeDeg
  int center() { return rangeDeg / 2; }
};

// Servo sweep: parks a servo at startDeg; while on, swings startDeg <-> endDeg. Off = back to startDeg.
struct ServoSweep {
  ServoMotor& servo;   ///< Servo to swing.
  int startDeg;        ///< Start/park angle (deg).
  int endDeg;          ///< Other end of the swing (deg).
  float degPerS;       ///< Swing speed (deg/s).

  bool on = false;   // web page button; starts off

  float pos = startDeg;
  bool toEnd = true;
  unsigned long lastUpdate = 0;

  void begin();                   // once in setup(), after servo.begin(): park at startDeg
  void setEnabled(bool enable);   // off -> back to startDeg
  void update();                  // every loop(): one step every 20 ms
};
