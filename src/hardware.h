#ifndef HARDWARE_H
#define HARDWARE_H

#include "config.h"

struct hardware_state {
  uint16_t lowCalibration;
  uint16_t highCalibration;
  uint16_t rawValue;
  uint16_t vsystem_mV;
  uint16_t vin_mV;
  uint16_t adc_1100mv;
  uint8_t value;
  bool usbConnected;
};

void hardware_init();
void hardware_update_input();
void hardware_update_side_measurements();

void hardware_setCalibrateHigh();
void hardware_setCalibrateLow();
void hardware_setCalibrateReset();

extern struct hardware_state hardware;

#endif