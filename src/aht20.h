#ifndef AHT20_H
#define AHT20_H

#include "config.h"

// AHT20 sensor data structure
struct AHT20Data {
  /**
   * Returns temperature in DegC, resolution is 0.01 DegC. Output value of “5123” equals 51.23 DegC.
   */
  int16_t temperature;      // Celsius
  uint8_t humidity;        // Percent
  int status;
};

extern AHT20Data aht20_data;

// Function declarations
void aht20_init();
void aht20_update(uint8_t tick);

#endif
