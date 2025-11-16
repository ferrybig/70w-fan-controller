#ifndef STATE_H
#define STATE_H

#include <Arduino.h>
#include "display.h"
#include "rtc_manager.h"
#include "aht20.h"
#include "bmp280.h"
#include "hardware.h"
#include "fan_control.h"
#include "serial_commands.h"

extern uint8_t state_update_tick;

void state_init();
void state_update();

#endif