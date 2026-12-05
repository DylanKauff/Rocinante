#include "beacon.h"

// ---------------- EdgeCounter ----------------

const int LIMIT = 32767;   // hardware count wraps to 0 here

bool EdgeCounter::begin(int pin) {
  pcnt_unit_config_t ucfg = {};
  ucfg.low_limit  = -LIMIT;
  ucfg.high_limit = LIMIT;

  pcnt_glitch_filter_config_t filter = {};
  filter.max_glitch_ns = 10000;

  pcnt_chan_config_t ccfg = {};
  ccfg.edge_gpio_num  = pin;
  ccfg.level_gpio_num = -1;   // no direction pin

  pcnt_channel_handle_t chan;
  bool ok = pcnt_new_unit(&ucfg, &unit) == ESP_OK &&
            pcnt_unit_set_glitch_filter(unit, &filter) == ESP_OK &&
            pcnt_new_channel(unit, &ccfg, &chan) == ESP_OK &&
            pcnt_channel_set_edge_action(chan, PCNT_CHANNEL_EDGE_ACTION_INCREASE,    // rising: +1
                                         PCNT_CHANNEL_EDGE_ACTION_HOLD) == ESP_OK &&  // falling: nothing
            pcnt_unit_enable(unit) == ESP_OK &&
            pcnt_unit_clear_count(unit) == ESP_OK &&
            pcnt_unit_start(unit) == ESP_OK;
  if (!ok) {
    Serial.printf("EdgeCounter: setup FAILED on pin %d\n", pin);
    unit = nullptr;
  }
  return ok;
}

long EdgeCounter::delta() {
  if (!unit) return 0;
  int now = 0;
  pcnt_unit_get_count(unit, &now);
  int d = now - last;
  if (d < 0) d += LIMIT;   // hardware wrapped back to 0
  last = now;
  return d;
}

// ---------------- Beacon ----------------

void Beacon::begin() {
  counter.begin(pin);
}

void Beacon::update() {
  unsigned long elapsed = millis() - windowStart;
  if (elapsed < windowMs) return;
  windowStart = millis();

  // pulses in the window -> Hz -> bucket
  float f = counter.delta() * 1000.0 / elapsed;
  if (f >= lo25 && f <= hi25)        candidate = LOW_GOAL_HZ;
  else if (f >= lo662 && f <= hi662) candidate = RAMP_GOAL_HZ;
  else                               candidate = 0;   // nothing, or noise

  // only change the output after `confirm` identical readings in a row
  inARow = (candidate == last) ? inARow + 1 : 1;
  if (inARow >= confirm) {
    freq = candidate;
    inARow = 0;
  }
  last = candidate;
}
