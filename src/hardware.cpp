#include "hardware.h"
#include <Wire.h>
#include <Arduino.h>
#include <EEPROM.h>
#include "fan_control.h"
#include "display.h"

struct hardware_state hardware;

uint16_t hardware_readsys() {
  // Set ADC to read internal 1.1V reference against AVCC
  ADMUX = (1 << REFS0) | (1 << MUX3) | (1 << MUX2) | (1 << MUX1);

  delay(2); // Wait for ADC to settle

  ADCSRA |= (1 << ADSC); // Start conversion
  while (bit_is_set(ADCSRA, ADSC)); // Wait for completion

  uint16_t result = ADCL;
  result |= ADCH << 8;

  // Set ADMUX back to default (AVCC with external capacitor at AREF)
  ADMUX = (1 << REFS0);

  // Calculate VREF in mV: VREF = 1100 * 1024 / ADC_reading
  return ((uint32_t)1100UL * 1023UL) / result;
}

uint16_t hardware_readPotentiometer() {
  uint16_t sum = 0;
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  sum += analogRead(POT_SENSE_PIN);
  return sum >> 4; // Average of 16 samples
}

uint8_t hardware_mapPotentiometer(uint16_t potValue) {
  uint16_t min = hardware.lowCalibration;
  uint16_t max = hardware.highCalibration;
  if (min == max || min > ADC_MAX_VALUE || max > ADC_MAX_VALUE) {
    // Invalid calibration, return 0%
    hardware.value = 0;
    return false;
  }
  if (min > max) {
    potValue = ADC_MAX_VALUE - potValue;
    uint16_t temp = min;
    min = max;
    max = temp;
  }
  // Apply calibration limits
  if (potValue <= min) {
    return 0;
  }
  if (potValue >= max) {
    return FAN_VALUE_RANGE;
  }

  // This calculation requires at least 18 bit math to avoid overflow, then requires 9 bits of storage
  uint32_t mapped =
	((uint32_t)(potValue - min) * (FAN_VALUE_RANGE * 2)) /
	(max - min);

  uint8_t result = (uint8_t)((mapped & 0b111111110) >> 1);
  bool lastBitIsSet = (mapped & 0b1) != 0;

  // Add deadzone rounding
  if (hardware.value >= result && lastBitIsSet) {
	  result += 1;
  }
  if (result > FAN_VALUE_RANGE) {
    result = FAN_VALUE_RANGE;
  }

  return result;
}

uint16_t hardware_readVinSense() {
  uint16_t adcValue = analogRead(VIN_SENSE_PIN);
  uint16_t vref = hardware_readsys();

  // Convert ADC to voltage: V = (ADC / 1024) * VREF
  // Then scale: 2.5V represents 12V, so multiply by (12/2.5) = 4.8
  uint32_t voltage = ((uint32_t)adcValue * vref * 48) / (1024 * 10);

  return (voltage > 65535) ? 65535 : (uint16_t)voltage;
}

void hardware_setAuxFan(bool enabled) {
  digitalWrite(AUX_OUT_PIN, enabled ? HIGH : LOW);
}

bool hardware_getUSBStatus() {
  return digitalRead(USB_SENSE_PIN) == LOW; // Low means USB connected
}

void hardware_writecalibration() {
  Wire.beginTransmission(AT24C32_ADDRESS);
  Wire.write(EEPROM_POT_CALIBRATION);
  Wire.write(hardware.lowCalibration & 0xFF);
  Wire.write((hardware.lowCalibration >> 8) & 0xFF);
  Wire.write(hardware.highCalibration & 0xFF);
  Wire.write((hardware.highCalibration >> 8) & 0xFF);
  Wire.endTransmission();
  // Also write to EEPROM on the microcontroller itself
  EEPROM.put(EEPROM_POT_CALIBRATION, hardware.lowCalibration & 0xFF);
  EEPROM.put(EEPROM_POT_CALIBRATION + 1, (hardware.lowCalibration >> 8) & 0xFF);
  EEPROM.put(EEPROM_POT_CALIBRATION + 2, hardware.highCalibration & 0xFF);
  EEPROM.put(EEPROM_POT_CALIBRATION + 3, (hardware.highCalibration >> 8) & 0xFF);
}

void hardware_setCalibrateHigh() {
  hardware.highCalibration = hardware.rawValue;
  hardware_writecalibration();
}

void hardware_setCalibrateLow() {
  hardware.lowCalibration = hardware.rawValue;
  hardware_writecalibration();
}

void hardware_setCalibrateReset() {
  hardware.lowCalibration = 0XFFFF;
  hardware.highCalibration = 0XFFFF;
  hardware_writecalibration();
}

void readCalibrationFromEEPROM() {
  // Read low calibration
  Wire.beginTransmission(AT24C32_ADDRESS);
  Wire.write(EEPROM_POT_CALIBRATION);
  Wire.endTransmission();

  Wire.requestFrom(AT24C32_ADDRESS, (uint8_t)4);
  if (Wire.available() >= 4) {
    hardware.lowCalibration = Wire.read();
    hardware.lowCalibration |= Wire.read() << 8;
    hardware.highCalibration = Wire.read();
    hardware.highCalibration |= Wire.read() << 8;
  }
  // If values are valid, return
  if (hardware.lowCalibration != 0xFFFF && hardware.highCalibration != 0xFFFF) {
    return;
  }

  // Fallback: read from internal EEPROM
  hardware.lowCalibration = EEPROM.read(EEPROM_POT_CALIBRATION);
  hardware.lowCalibration |= EEPROM.read(EEPROM_POT_CALIBRATION + 1) << 8;
  hardware.highCalibration = EEPROM.read(EEPROM_POT_CALIBRATION + 2);
  hardware.highCalibration |= EEPROM.read(EEPROM_POT_CALIBRATION + 3) << 8;
}

void hardware_init() {
  // Set ADC reference to AVCC with external capacitor at AREF pin
  ADMUX = (1 << REFS0);

  // Configure pins
  pinMode(POT_SENSE_PIN, INPUT);
  pinMode(VIN_SENSE_PIN, INPUT);
  pinMode(USB_SENSE_PIN, INPUT_PULLUP);

  // Initialize state structure
  hardware.lowCalibration = 0xffff;
  hardware.highCalibration = 0xffff;
  hardware.value = 0;
  hardware.vsystem_mV = 0;
  hardware.vin_mV = 0;
  hardware.usbConnected = false;

  // Read calibration values from EEPROM
  readCalibrationFromEEPROM();

  if (hardware.lowCalibration == hardware.highCalibration || hardware.lowCalibration > ADC_MAX_VALUE || hardware.highCalibration > ADC_MAX_VALUE) {
    Serial.println(F("Hardware: Calibration not set or invalid"));
  } else {
    Serial.println(F("Hardware: OK"));
  }
}

void hardware_update_input() {
  // Update potentiometer value
  uint16_t rawValue = hardware_readPotentiometer();
  if (abs((int16_t)rawValue - (int16_t)hardware.rawValue) < 10) {
    return; // No change - within deadzone
  }
  hardware.rawValue = rawValue;
  uint8_t mappedPot = hardware_mapPotentiometer(hardware.rawValue);
  if(mappedPot != hardware.value) {
    hardware.value = mappedPot;
    fan_set_speed();
    display_mark_update(SCREEN_UPDATE_FAN);
  }
}

void hardware_update_side_measurements() {

  // Update voltage readings
  uint16_t reading = hardware_readsys();
  if (hardware.vsystem_mV != reading) {
    hardware.vsystem_mV = reading;
    //display_mark_update(SCREEN_UPDATE_VOLTAGE);
  }

  reading = hardware_readVinSense();
  if (hardware.vin_mV != reading) {
    hardware.vin_mV = reading;
    //display_mark_update(SCREEN_UPDATE_VOLTAGE);
  }

  // Update USB connection status
  bool usbStatus = hardware_getUSBStatus();
  if (hardware.usbConnected != usbStatus) {
    hardware.usbConnected = usbStatus;
    display_mark_update(SCREEN_UPDATE_USB);
  }
}