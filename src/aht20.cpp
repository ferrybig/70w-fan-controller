#include "aht20.h"
#include <Wire.h>
#include "display.h"

AHT20Data aht20_data;

void aht20_init() {
  aht20_data.status = STATUS_NOT_READY;

  Wire.beginTransmission(AHT20_ADDRESS);
  uint8_t error = Wire.endTransmission(true);
  if (error != 0) {
    aht20_data.status = STATUS_ERROR;
    Serial.println(F("AHT20: Fail"));
    return;
  }
  Serial.println(F("AHT20: OK"));
}

void aht20_measure() {
  Wire.beginTransmission(AHT20_ADDRESS);
  Wire.write(0xAC);  // Trigger measurement command
  Wire.write(0x33);
  Wire.write(0x00);
  uint8_t error = Wire.endTransmission(true);
  if (error != 0) {
    aht20_data.status = STATUS_ERROR;
  }
}

void aht20_update(uint8_t tick) {
  tick = tick % 128;
  if (tick == 1) {
    aht20_measure();
  } else if (tick == 11) {
    Wire.requestFrom(AHT20_ADDRESS, (uint8_t)6);
    if (Wire.available() < 6) {
      aht20_data.status = STATUS_ERROR;
      return;
    }
    uint8_t data[6];
    for (int i = 0; i < 6; i++) {
      data[i] = Wire.read();
    }

    // Parse humidity (20 bits)
    uint32_t humidity_raw =
      ((uint32_t)data[1] << 12) |
      ((uint32_t)data[2] << 4) |
      (data[3] >> 4);
    uint8_t converted = (uint8_t)((humidity_raw * 100) >> 20);
    if (converted != aht20_data.humidity) {
      aht20_data.humidity = converted;
      display_mark_update(SCREEN_UPDATE_SENSORS);
    }

    // Parse temperature (20 bits)
    uint32_t temp_raw =
      (((uint32_t)data[3] & 0x0F) << 16) |
      ((uint32_t)data[4] << 8) |
      data[5];
    // AHT20: temp = (raw / 2^20) * 200 - 50 (°C)
    // Multiply by 100 to represent 1°C as 100
    float temp_celsius = ((temp_raw * 200.0f) / 1048576.0f) - 50.0f;
    int16_t converted1 = (int16_t)(temp_celsius * 100);
    if (converted1 != aht20_data.temperature) {
      aht20_data.temperature = converted1;
      display_mark_update(SCREEN_UPDATE_SENSORS);
    }
    aht20_data.status = STATUS_OK;
  }
}
