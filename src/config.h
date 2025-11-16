#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// Pin definitions (ATmega328P physical pins)
#define POT_SENSE_PIN     A1    // Pin 24 (PC1)
#define VIN_SENSE_PIN     A0    // Pin 23 (PC0)
#define FAN_OUT_PIN       3     // Pin 5 (PD3) - Timer2 OC2B
// #define FAN_TACH_PIN      5     // Pin 11 (PD5) - Not used (fan has no tachometer)
#define AUX_OUT_PIN       8     // Pin 14 (PB0)
#define USB_SENSE_PIN     12    // Pin 18 (PB4)
#define RTC_ALARM_PIN     A3     // Pin 26 (PC3)

// SPI OLED pins
#define OLED_DC_PIN       9     // Pin 15 (PB1)
#define OLED_CS_PIN       10    // Pin 16 (PB2)
#define OLED_RES_PIN      5     // Pin 6 (PD4)
#define OLED_MOSI_PIN     11    // Pin 17 (PB3) - Hardware SPI
#define OLED_SCK_PIN      13    // Pin 19 (PB5) - Hardware SPI

// Display dimensions
#define OLED_WIDTH 128
#define OLED_HEIGHT 64

// I2C addresses
#define DS3231_ADDRESS    (uint8_t)0x68
#define AT24C32_ADDRESS   (uint8_t)0x57
#define AHT20_ADDRESS     (uint8_t)0x38
#define BMP280_ADDRESS  (uint8_t)0x77

// EEPROM addresses
#define EEPROM_POT_CALIBRATION    0x00 // 4 bytes in length

// Screen update flags
#define SCREEN_UPDATE_TIME        0x01
#define SCREEN_UPDATE_SENSORS     0x02
//#define SCREEN_UPDATE_VOLTAGE     0x04
#define SCREEN_UPDATE_FAN         0x08
#define SCREEN_UPDATE_AUX         0x10
#define SCREEN_UPDATE_USB         0x20

// System constants
#define ADC_MAX_VALUE     1023    // 10-bit ADC
#define FAN_MIN_VALUE      23      // 15% minimum PWM
#define FAN_MAX_VALUE      140      // 90% maximum PWM
#define FAN_VALUE_RANGE   (FAN_MAX_VALUE - FAN_MIN_VALUE) // 117 steps
#define PWM_FREQUENCY     100     // 100Hz PWM frequency

// Serial command buffer size
#define SERIAL_BAUD_RATE  115200
#define CMD_BUFFER_SIZE   32

#define STATUS_OK        0
#define STATUS_NOT_READY 1
#define STATUS_ERROR     2
#define STATUS_FATAL_ERROR 3

#endif