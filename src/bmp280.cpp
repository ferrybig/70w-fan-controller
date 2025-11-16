#include "bmp280.h"
#include <Wire.h>

BMP280Data bmp280;

void bmp280_init() {
  bmp280.status = STATUS_NOT_READY;

  // Set BMP280 to normal mode, standard resolution
  Wire.beginTransmission(BMP280_ADDRESS);
  Wire.write(0xF4); // ctrl_meas register
  Wire.write(0x27); // Normal mode, temp and pressure oversampling x1
  byte error = Wire.endTransmission();
  if (error != 0) {
    bmp280.status = STATUS_FATAL_ERROR;
    Serial.println(F("BMP280: Fail"));
    return;
  }

  Wire.beginTransmission(BMP280_ADDRESS);
  Wire.write(0xF5); // config register
  Wire.write(0b10100000); // Standby time 1000ms, filter off
  Wire.endTransmission(true);

  Wire.beginTransmission(BMP280_ADDRESS);
  Wire.write(0x88); // Start of calibration registers
  Wire.endTransmission(true);

  Wire.requestFrom(BMP280_ADDRESS, (uint8_t)24); // Read 24 bytes of calibration data
  if (Wire.available() >= 24) {
    bmp280.dig_T1 = Wire.read() | (Wire.read() << 8);
    bmp280.dig_T2 = Wire.read() | (Wire.read() << 8);
    bmp280.dig_T3 = Wire.read() | (Wire.read() << 8);
    bmp280.dig_P1 = Wire.read() | (Wire.read() << 8);
    bmp280.dig_P2 = Wire.read() | (Wire.read() << 8);
    bmp280.dig_P3 = Wire.read() | (Wire.read() << 8);
    bmp280.dig_P4 = Wire.read() | (Wire.read() << 8);
    bmp280.dig_P5 = Wire.read() | (Wire.read() << 8);
    bmp280.dig_P6 = Wire.read() | (Wire.read() << 8);
    bmp280.dig_P7 = Wire.read() | (Wire.read() << 8);
    bmp280.dig_P8 = Wire.read() | (Wire.read() << 8);
    bmp280.dig_P9 = Wire.read() | (Wire.read() << 8);
  }

  Serial.println(F("BMP280: OK"));
}

int32_t bmp280_compensateTemperature(int32_t adc_T) {
  int32_t var1, var2;
  var1 = ((((adc_T >> 3) - ((int32_t)bmp280.dig_T1 << 1))) * ((int32_t)bmp280.dig_T2)) >> 11;
  var2 = (((((adc_T >> 4) - ((int32_t)bmp280.dig_T1)) * ((adc_T >> 4) - ((int32_t)bmp280.dig_T1))) >> 12) * ((int32_t)bmp280.dig_T3)) >> 14;
  return var1 + var2;
}
// Returns pressure in Pa as unsigned 32 bit integer. Output value of “96386” equals 96386 Pa = 963.86 hPa
uint32_t bmp280_compensatePressure(int32_t adc_P, int32_t t_fine) {
  int64_t var1, var2, p;
  var1 = ((int64_t)t_fine) - 128000;
  var2 = var1 * var1 * (int64_t)bmp280.dig_P6;
  var2 = var2 + ((var1 * (int64_t)bmp280.dig_P5) << 17);
  var2 = var2 + (((int64_t)bmp280.dig_P4) << 35);
  var1 = ((var1 * var1 * (int64_t)bmp280.dig_P3) >> 8) + ((var1 * (int64_t)bmp280.dig_P2) << 12);
  var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)bmp280.dig_P1) >> 33;
  if (var1 == 0) return 0;
  p = 1048576 - adc_P;
  p = (((p << 31) - var2) * 3125) / var1;
  var1 = (((int64_t)bmp280.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
  var2 = (((int64_t)bmp280.dig_P8) * p) >> 19;
  p = ((p + var1 + var2) >> 8) + (((int64_t)bmp280.dig_P7) << 4);
  return (uint32_t)(p >> 8); // Convert from Q24.8 format to Pa
}

void bmp280_update(uint8_t tick) {
  if (tick % 128 != 0 && bmp280.status != STATUS_FATAL_ERROR) {
    return; // Update every 128 ticks
  }

  // Read temperature and pressure data registers (0xF7-0xFC)
  Wire.beginTransmission(BMP280_ADDRESS);
  Wire.write(0xF7); // pressure MSB register
  Wire.endTransmission(true);

  Wire.requestFrom(BMP280_ADDRESS, (uint8_t)6); // Read 6 bytes for both pressure and temperature
  if (Wire.available() < 6) {
    bmp280.status = STATUS_ERROR;
    Wire.endTransmission(true);
    return;
  }
  // Read pressure data (0xF7-0xF9)
  uint32_t pressure_raw =
    ((uint32_t)Wire.read() << 12) |
    ((uint32_t)Wire.read() << 4) |
    (Wire.read() >> 4);

  // Read temperature data (0xFA-0xFC)
  uint32_t temperature_raw =
    ((uint32_t)Wire.read() << 12) |
    ((uint32_t)Wire.read() << 4) |
    (Wire.read() >> 4);
  Wire.endTransmission(true);

  if (bmp280.temperature_raw != temperature_raw) {
    bmp280.temperature_raw = temperature_raw;
    // Apply calibration compensation
    bmp280.t_fine = bmp280_compensateTemperature(temperature_raw);
    bmp280.temperature = (bmp280.t_fine * 5 + 128) >> 8;
  }
  if (bmp280.pressure_raw != pressure_raw || bmp280.temperature_raw != temperature_raw) {
    bmp280.pressure_raw = pressure_raw;
    uint32_t pressure_comp = bmp280_compensatePressure(pressure_raw, bmp280.t_fine);
    bmp280.pressure = pressure_comp;
  }
  bmp280.status = STATUS_OK;
}
