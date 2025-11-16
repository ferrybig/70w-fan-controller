#ifndef FAN_CONTROL_H
#define FAN_CONTROL_H

#include "config.h"
#include "hardware.h"

enum FanMode: uint8_t {
  FAN_MODE_AUTO = 0,
  FAN_MODE_OFF = 1,
  FAN_MODE_ON = 2,
  FAN_MODE_TIMER = 3,
};

struct fan_state {
  enum FanMode currentFanMode;
  uint8_t fanValue;
};

void fan_init();
void fan_set_speed();
void fan_set_mode(enum FanMode mode);
char* fan_get_mode();

extern struct fan_state fan;
#endif