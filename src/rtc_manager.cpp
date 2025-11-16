#include "rtc_manager.h"
#include <Wire.h>
#include "display.h"
#include "config.h"

DateTime rtc;

uint8_t bcdToDec(uint8_t val) {
  return ((val >> 4) * 10) + (val & 0x0F);
}

uint8_t decToBcd(uint8_t val) {
  return ((val / 10) << 4) + (val % 10);
}

void rtc_read() {
  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(0x00); // Start at seconds register
  Wire.endTransmission();

  Wire.requestFrom(DS3231_ADDRESS, (uint8_t)7);
  if (Wire.available() < 7) {
    rtc.status = STATUS_ERROR;
    return;
  }
  rtc.second = bcdToDec(Wire.read());
  rtc.minute = bcdToDec(Wire.read());

  uint8_t hour = Wire.read();
  if (hour & 0x40) { // 12-hour mode
    //rtc.is24Hour = false;
    rtc.hour = bcdToDec(hour & 0x1F);
  } else { // 24-hour mode
    //rtc.is24Hour = true;
    rtc.hour = bcdToDec(hour & 0x3F);
  }

  Wire.read(); // Skip day of week
  rtc.day = bcdToDec(Wire.read());
  rtc.month = bcdToDec(Wire.read() & 0x7F);
  rtc.year = 2000 + bcdToDec(Wire.read());
  rtc.status = STATUS_OK;
}

void rtc_write() {
  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(0x00); // Start at seconds register
  Wire.write(decToBcd(rtc.second));
  Wire.write(decToBcd(rtc.minute));

  //if (rtc.is24Hour) {
    //Wire.write(decToBcd(rtc.hour)); // 24-hour format
  //} else {
    Wire.write(decToBcd(rtc.hour) | 0x40); // 12-hour format
  //}

  Wire.write(rtc.dayOfWeek); // Day of week (1 = Sunday)
  Wire.write(decToBcd(rtc.day));
  Wire.write(decToBcd(rtc.month));
  Wire.write(decToBcd(rtc.year - 2000));
  Wire.endTransmission(true);

  display_mark_update(SCREEN_UPDATE_TIME);
}

void rtc_init() {
  // Set up alarm interrupt (Note: Pin 19/A5 doesn't support hardware interrupts on Uno)
  // We'll use polling instead
  pinMode(RTC_ALARM_PIN, INPUT_PULLUP);
  rtc.status = STATUS_NOT_READY;

  // Configure DS3231 Alarm 2 for every minute
  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(0x0B); // Alarm 2 minutes register
  Wire.write(0x80); // Match minutes (A2M2 = 1, don't care about minutes)
  uint8_t err = Wire.endTransmission(true);
  if (err != 0) {
    rtc.status = STATUS_FATAL_ERROR;
    Serial.println(F("RTC: Fail"));
    return;
  }

  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(0x0C); // Alarm 2 hours register
  Wire.write(0x80); // Match hours (A2M3 = 1, don't care about hours)
  Wire.endTransmission(true);

  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(0x0D); // Alarm 2 day register
  Wire.write(0x80); // Match day (A2M4 = 1, don't care about day)
  Wire.endTransmission(true);

  // Enable Alarm 2 interrupt
  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(0x0E); // Control register
  Wire.write(0x06); // Enable Alarm 2 interrupt, disable square wave
  Wire.endTransmission(true);

  // Clear alarm flags
  Wire.beginTransmission(DS3231_ADDRESS);
  Wire.write(0x0F); // Status register
  Wire.write(0x00); // Clear alarm flags
  Wire.endTransmission(true);

  // Read initial time
  rtc_read();
}

void rtc_update() {
  // Poll the alarm pin instead of using interrupt
  bool currentAlarmState = digitalRead(RTC_ALARM_PIN);

  if (currentAlarmState == LOW) {
    // Clear alarm flag in DS3231
    Wire.beginTransmission(DS3231_ADDRESS);
    Wire.write(0x0F); // Status register
    Wire.write(0x00); // Clear alarm flags
    Wire.endTransmission();

    rtc_read();
    display_mark_update(SCREEN_UPDATE_TIME);
  }
}

void rtc_hour_add() {
  rtc.hour++;
  if (rtc.hour >= 24) {
    rtc.hour = 0;
  }
  rtc_write();
}

void rtc_hour_subtract() {
  if (rtc.hour == 0) {
    rtc.hour = 23;
  } else {
    rtc.hour--;
  }
  rtc_write();
}
