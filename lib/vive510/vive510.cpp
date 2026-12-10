/*
 * MEAM510 hacks for Vive Interface V2
 * Dec 2021
 * Use at your own risk
 * 
 * Mark Yim
 * University of Pennsylvania
 * copyright (c) 2021 All Rights Reserved
 */

#include "vive510.h"
//#define VIVE_DEBUG
//#define VIVE_DEBUG2

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// need global interrupt Arduino attachInterrupt won't take member function as interrupt
// need to pass THIS as arg since all vive object interrupts call same global interrupt 
void IRAM_ATTR m_pulseISR(void *v) {
  portENTER_CRITICAL_ISR(&mux);
  static_cast<Vive510 *>(v)->pulseISR(micros());
  portEXIT_CRITICAL_ISR(&mux);  
}

Vive510::Vive510(int pin) {
  m_pin = pin;
}

void IRAM_ATTR Vive510::pulseISR(uint32_t us) {
    m_edges++;   // EDITED (Rocinante): count interrupts (diagnostic)
    if (digitalRead(m_pin)==HIGH) {
      m_usRising = us;
    }
    else { 
      m_usFalling = us;
    }
    if (m_vivestatus == VIVE_RECEIVING)   processPulse();
}


uint16_t Vive510::xCoord(){
  return m_xCoord;
}

uint16_t Vive510::yCoord(){
  return m_yCoord;
}

uint32_t Vive510::lastSweepUs(){
  return m_lastSweepUs;
}

// EDITED (Rocinante): the sync flash width says which axis the next sweep is. Widths come in steps of ~10.5 us,
// and even steps = J (y sweep), odd steps = K (x sweep). Our circuits measure ~66.5, 77, 87.5, 98 us
// (testsS2/vive_test). The original bands had their edges at 75, 85, 95 us -- right on top of those -- so a
// flash 1 us off got the wrong label and the sweep was stored as the wrong axis (x and y mixed up).
// Now: round to the nearest step, so every edge sits halfway between two steps (~5 us margin each side).
// Integer math only, in IRAM: this runs inside the interrupt, and a slow interrupt on one Vive pin delays the
// other pin's timestamps (the flash hits both at once), stretching its widths.
#define SYNC_FIRST_TENTHS 665   // measured width of the shortest sync flash (tenths of us)
#define SYNC_STEP_TENTHS  105   // width added per step (tenths of us)

static int IRAM_ATTR syncStep(uint32_t pulsewidth) {
  int tenths = (int)pulsewidth * 10;
  if (tenths <= SYNC_FIRST_TENTHS) return 0;
  return (tenths - SYNC_FIRST_TENTHS + SYNC_STEP_TENTHS / 2) / SYNC_STEP_TENTHS;
}

int IRAM_ATTR Vive510::isKPulse(uint32_t pulsewidth){
  return syncStep(pulsewidth) % 2 != 0;   // odd step = x sweep next
}

int IRAM_ATTR Vive510::isJPulse(uint32_t pulsewidth){
  return syncStep(pulsewidth) % 2 == 0;   // even step = y sweep next
}

// EDITED (Rocinante): each sweep is timed from the end of the sync flash before it (not from whatever pulse came
// last), and each flash's x/y label is used for ONE sweep only. Before, an extra pulse (reflection, glitch) could
// shift the timing or reuse the label, so a sweep got stored as the wrong axis (x and y mixed up).
void IRAM_ATTR Vive510::processPulse() {
  if (m_lastFalling == m_usFalling) return;   // no new pulse ended
  m_lastFalling = m_usFalling;
  int pulsewidth = m_usFalling - m_usRising;

  if (pulsewidth > m_sweepWidth) {   // sync flash: remember its label + when it ended
    if (pulsewidth > 140) m_pulseType = 0;   // too long: bad pulse
    else m_pulseType = isKPulse(pulsewidth) ? KTYPE : JTYPE;
    m_flashFalling = m_usFalling;
  } else {                           // sweep: time since the flash = the coordinate
    uint32_t coord = m_usRising - m_flashFalling;
    if (m_pulseType == JTYPE) m_yCoord = coord;
    if (m_pulseType == KTYPE) m_xCoord = coord;
    if (m_pulseType != 0) m_lastSweepUs = m_usRising;
    m_pulseType = 0;   // label used up: a second sweep before the next flash is ignored
    m_spurious = 0;
  }
  if (m_spurious++ > 60) m_vivestatus = VIVE_SYNC_ONLY;
}

void Vive510::start() {
  // use ESP32 version of attachInterrupt to allow THIS argument
  attachInterruptArg(digitalPinToInterrupt(m_pin), m_pulseISR,  this,  CHANGE);
}

void Vive510::begin() {
  pinMode(m_pin, INPUT);  
  start();
}
  
void Vive510::begin(int pin) {
  m_pin = pin;
  pinMode(m_pin, INPUT);  
  start();
}
  
void Vive510::stop() {
  detachInterrupt(digitalPinToInterrupt(m_pin));
}

int Vive510::status() {
  return m_vivestatus;
}

uint32_t  Vive510::sync(int reps){
  int i=0;
  uint32_t m_lastFalling;
  uint32_t startms = millis();
  m_lastFalling = m_usFalling;
  
  while (millis()-startms < (reps+1)*1000/120) { // count  pulses
    if (m_lastFalling != m_usFalling) {
      m_lastFalling = m_usFalling;
      i++;
    }
    yield();
  }

  if (i == 0) {
    m_vivestatus = VIVE_NO_SIGNAL; // just for debugging info
#ifdef VIVE_DEBUG2
    ets_printf("no signal ");
#endif
  }
  else if (i < 2*reps) {
    m_vivestatus = VIVE_SYNC_ONLY; // just for debugging info
#ifdef VIVE_DEBUG2
 ets_printf("missing some pulses %d/%d ",i,2*reps);
#endif
  } 
  else {
    m_vivestatus = VIVE_RECEIVING;
#ifdef VIVE_DEBUG2
  ets_printf(" Sweep and Sync received ");
#endif
  }
 
  return m_vivestatus;
}
