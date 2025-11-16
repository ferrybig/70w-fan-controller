#ifndef BMP280_H
#define BMP280_H

#include "config.h"

// BMP280 sensor data structure
struct BMP280Data {
  // t_fine carries fine temperature as global value
  int32_t t_fine;
  uint32_t pressure_raw;
  uint32_t temperature_raw;
  uint32_t pressure;        // Pa
  /**
   * Returns temperature in DegC, resolution is 0.01 DegC. Output value of “5123” equals 51.23 DegC.
   */
  int16_t temperature;     // Celsius

  // BMP280 calibration data structure
  uint16_t dig_T1;
  int16_t dig_T2;
  int16_t dig_T3;
  uint16_t dig_P1;
  int16_t dig_P2;
  int16_t dig_P3;
  int16_t dig_P4;
  int16_t dig_P5;
  int16_t dig_P6;
  int16_t dig_P7;
  int16_t dig_P8;
  int16_t dig_P9;
  uint8_t status;
};

extern BMP280Data bmp280;

// Function declarations
void bmp280_init();
void bmp280_update(uint8_t tick);

#endif
