#include <Arduino.h>
#include "config.h"
#include "hardware.h"
#include "display.h"
#include "rtc_manager.h"
#include "serial_commands.h"
#include "fan_control.h"
#include "state.h"


void setup() {
  Wire.setWireTimeout(25000, true);
  Wire.begin();
  Serial.begin(SERIAL_BAUD_RATE);
  state_init();
}

void loop() {
  state_update();
}
