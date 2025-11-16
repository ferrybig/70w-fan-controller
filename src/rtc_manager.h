#ifndef RTC_MANAGER_H
#define RTC_MANAGER_H

#include "config.h"

// Time structure
struct DateTime {
  uint16_t year;
  uint8_t month;
  uint8_t day;
  uint8_t hour;
  uint8_t minute;
  uint8_t second;
  uint8_t dayOfWeek;
  uint8_t status;
};

// Function declarations
void rtc_init();
void rtc_update();
void rtc_hour_add();
void rtc_hour_subtract();
void rtc_write();

extern DateTime rtc;

#endif