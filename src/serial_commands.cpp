#include "serial_commands.h"
#include "rtc_manager.h"
#include "fan_control.h"
#include "hardware.h"

struct serial_state serial;

void serial_init() {
  memset(serial.commandBuffer, 0, sizeof(serial.commandBuffer));
  serial.commandIndex = 0;
  serial.commandIgnored = false;
  Serial.println(F("Serial: OK"));
}

void serial_showHelp() {
  Serial.println(F("Available commands:"));
  Serial.println(F("help                       - Show this help"));
  Serial.println(F("time YYYY-MM-DD HH:MM:SS W - Set time (24h format)"));
  Serial.println(F("time summer                - Switch to summer time (+1 hour)"));
  Serial.println(F("time winter                - Switch to winter time (-1 hour)"));
  Serial.println(F("time                       - Show current time"));
  Serial.println(F("fan off                    - Turn fan off"));
  Serial.println(F("fan on                     - Turn fan on (100%)"));
  Serial.println(F("fan auto                   - Enable automatic fan control"));
  Serial.println(F("fan                        - Show fan mode"));
  Serial.println(F("calibrate high             - Set current pot position as high"));
  Serial.println(F("calibrate low              - Set current pot position as low"));
  Serial.println(F("calibrate                  - Show calibration values"));
}

void serial_handleTimeCommand() {
  const char* arg1 = strtok(NULL, " ");

  // If no arguments, show current time
  if (!arg1) {
    Serial.print(rtc.year);
    Serial.print(F("-"));
    if (rtc.month < 10) Serial.print(F("0"));
    Serial.print(rtc.month);
    Serial.print(F("-"));
    if (rtc.day < 10) Serial.print(F("0"));
    Serial.print(rtc.day);
    Serial.print(F(" "));
    if (rtc.hour < 10) Serial.print(F("0"));
    Serial.print(rtc.hour);
    Serial.print(F(":"));
    if (rtc.minute < 10) Serial.print(F("0"));
    Serial.print(rtc.minute);
    Serial.print(F(":"));
    if (rtc.second < 10) Serial.print(F("0"));
    Serial.print(rtc.second);
    Serial.print(F(" "));
    Serial.println(rtc.dayOfWeek);
    return;
  }

  // Handle summer/winter time adjustment
  if (strcmp(arg1, "summer") == 0) {
    rtc_hour_add();
    Serial.println(F("Switched to summer time (+1 hour)"));
    return;
  }

  if (strcmp(arg1, "winter") == 0) {
    rtc_hour_subtract();
    Serial.println(F("Switched to winter time (-1 hour)"));
    return;
  }

  // Handle setting time (format: YYYY-MM-DD HH:MM:SS W)
  const char* dateStr = arg1;
  const char* timeStr = strtok(NULL, " ");
  const char* dayOfWeekStr = strtok(NULL, " ");

  if (!timeStr || !dayOfWeekStr) {
    Serial.println(F("Usage: time YYYY-MM-DD HH:MM:SS W"));
    return;
  }

  // Parse date
  int year, month, day, hour, minute, second, dayOfWeek;

  if (sscanf(dateStr, "%d-%d-%d", &year, &month, &day) != 3) {
    Serial.println(F("Invalid date format"));
    return;
  }

  // Parse time
  if (sscanf(timeStr, "%d:%d:%d", &hour, &minute, &second) != 3) {
    Serial.println(F("Invalid time format"));
    return;
  }

  // Parse day of week
  if (sscanf(dayOfWeekStr, "%d", &dayOfWeek) != 1 || dayOfWeek < 1 || dayOfWeek > 7) {
    Serial.println(F("Invalid day of week (1=Mon, 7=Sun)"));
    return;
  }

  rtc.year = year;
  rtc.month = month;
  rtc.day = day;
  rtc.hour = hour;
  rtc.minute = minute;
  rtc.second = second;
  //rtc.is24Hour = true;
  rtc.dayOfWeek = dayOfWeek;

  rtc_write();
  Serial.println(F("Time set successfully"));
}

void serial_handleFanCommand() {
  const char* subCommand = strtok(NULL, " ");
  if (!subCommand) {
    Serial.print(F("Fan mode: "));
    switch (fan.currentFanMode) {
      case FAN_MODE_OFF:
        Serial.println(F("OFF"));
        break;
      case FAN_MODE_ON:
        Serial.println(F("ON"));
        break;
      case FAN_MODE_AUTO:
        Serial.println(F("AUTO"));
        break;
      case FAN_MODE_INIT:
        Serial.println(F("INIT"));
        break;
      case FAN_MODE_SAFE_MODE:
        Serial.println(F("SAFE MODE"));
        break;
      default:
        Serial.println(F("UNKNOWN"));
    }
    return;
  }

  if (strcmp(subCommand, "off") == 0) {
    fan_set_mode(FAN_MODE_OFF);
    Serial.println(F("Fan set to OFF"));
  }
  else if (strcmp(subCommand, "on") == 0) {
    fan_set_mode(FAN_MODE_ON);
    Serial.println(F("Fan set to ON"));
  }
  else if (strcmp(subCommand, "auto") == 0) {
    fan_set_mode(FAN_MODE_AUTO);
    Serial.println(F("Fan set to AUTO"));
  }
  else {
    Serial.println(F("Usage: fan [off|on|auto]"));
  }
}

void serial_handleCalibrateCommand() {
  const char* subCommand = strtok(NULL, " ");
  if (!subCommand) {
    Serial.print(F("Current calibration - Low: "));
    Serial.print(hardware.lowCalibration);
    Serial.print(F(", High: "));
    Serial.print(hardware.highCalibration);
    Serial.print(F(" (Raw pot value: "));
    Serial.print(hardware.rawValue);
    Serial.println(F(")"));
    return;
  }

  if (strcmp(subCommand, "high") == 0) {
    hardware_setCalibrateHigh();
    Serial.println(F("High calibration point set"));
  }
  else if (strcmp(subCommand, "low") == 0) {
    hardware_setCalibrateLow();
    Serial.println(F("Low calibration point set"));
  }
  else {
    Serial.println(F("Usage: calibrate [high|low]"));
  }
}

void serial_executeCommand(char* command) {
  // Parse command
  char* token = strtok(command, " ");
  if (!token) return;

  if (strcmp(token, "help") == 0) {
    serial_showHelp();
  } else if (strcmp(token, "time") == 0) {
    serial_handleTimeCommand();
  } else if (strcmp(token, "fan") == 0) {
    serial_handleFanCommand();
  } else if (strcmp(token, "calibrate") == 0) {
    serial_handleCalibrateCommand();
  } else {
    Serial.print(F("Unknown command: "));
    Serial.println(token);
  }
}

void serial_update() {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\0') {
      // Null byte - ignore further commands until newline
      serial.commandIgnored = true;
      serial.commandBuffer[0] = '\0';
      continue;
    }

    if (c == '\n') {
      // End of command
      if (serial.commandIgnored) {
        serial.commandIgnored = false;
        serial.commandIndex = 0;
        memset(serial.commandBuffer, 0, sizeof(serial.commandBuffer));
        continue;
      }

      serial.commandBuffer[serial.commandIndex] = '\0';
      if (serial.commandIndex == 0) {
        Serial.println(F("type `help` for help"));
      } else {
        serial_executeCommand(serial.commandBuffer);
      }

      // Reset buffer
      serial.commandIndex = 0;
      memset(serial.commandBuffer, 0, sizeof(serial.commandBuffer));
      continue;
    }

    if (serial.commandIgnored) {
      continue;
    }

    if (serial.commandIndex >= CMD_BUFFER_SIZE - 1) {
      // Buffer overflow
      Serial.println(F("Error: Command too long"));
      serial.commandIgnored = true;
      continue;
    }

    serial.commandBuffer[serial.commandIndex++] = c;
  }
}