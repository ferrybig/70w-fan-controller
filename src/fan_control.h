#ifndef FAN_CONTROL_H
#define FAN_CONTROL_H

#include "config.h"
#include "hardware.h"

enum FanMode {
  FAN_MODE_AUTO = 0,
  FAN_MODE_OFF = 1,
  FAN_MODE_ON = 2,
  FAN_MODE_INIT = 3,
  FAN_MODE_SAFE_MODE = 4,
};

struct fan_state {
  uint16_t rpm;
  enum FanMode currentFanMode;
  uint8_t fanValue;
};

void fan_init();
void fan_update();
void fan_set_speed();
void fan_set_mode(enum FanMode mode);

extern struct fan_state fan;
#endif