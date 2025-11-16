#include "display.h"
#include "hardware.h"
//#include "sensors.h"
#include "rtc_manager.h"
#include "fan_control.h"
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

int8_t update_flags = 0xff;

// Create display object using SPI constructor
// Parameters: width, height, MOSI, CLK, DC, RESET, CS
#if(OLED_MOSI_PIN != PIN_SPI_MOSI || OLED_SCK_PIN != PIN_SPI_SCK)
  static_assert(false, "Please use hardware SPI pins for MOSI (11) and SCK (13) on Arduino Uno.");
#else
  Adafruit_SSD1306 display(
    OLED_WIDTH, OLED_HEIGHT, &SPI,
    OLED_DC_PIN, OLED_RES_PIN, OLED_CS_PIN);
#endif

enum Align {
  ALIGN_LEFT = (uint8_t)0,
  ALIGN_CENTER = (uint8_t)1,
  ALIGN_RIGHT = (uint8_t)2
};

void display_draw_text(const char *buf, Align align, int font, int x, int y) {
  display.setTextSize(font);
  display.setTextColor(SSD1306_WHITE);
  if (align == ALIGN_LEFT) {
    // Left align
    display.setCursor(x, y);
    display.print(buf);
    return;
  }
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(buf, 0, 0, &x1, &y1, &w, &h); //calc width of new string

  if (align == ALIGN_CENTER) {
    // Center align
    display.setCursor(x - w / 2, y);
    display.print(buf);
  } else if (align == ALIGN_RIGHT) {
    // Right align
    display.setCursor(x - w, y);
    display.print(buf);
  }
}

void display_render() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.setTextColor(SSD1306_WHITE);

  char buffer[20];
  snprintf(buffer, sizeof(buffer), "%02d-%02d-%04d", rtc.day, rtc.month, rtc.year);
  display_draw_text(buffer, ALIGN_CENTER, 1, 63, 3);

  snprintf(buffer, sizeof(buffer), "%02d:%02d", rtc.hour, rtc.minute);
  display_draw_text(buffer, ALIGN_CENTER, 3, 63, 21);

  if (fan.rpm != 0 || hardware.value != 0) {
    display.setCursor(0, 45);
    display.setTextSize(1);
    if (hardware.highCalibration == hardware.lowCalibration) {
      display.print(F("REQ:ERR"));
    } else {
      display.print(F("REQ:"));
      display.print(hardware.value);
      display.print(F("/"));
      display.print(FAN_VALUE_RANGE);
    }

    display.setCursor(64, 36);
    display.setTextSize(1);
    display.print(F("RPM:"));
    display.print(fan.rpm);
  }



  snprintf(buffer, sizeof(buffer), "%02dC", aht20_data.temperature / 100);
  display_draw_text(buffer, ALIGN_LEFT, 1, 0, 55);

  snprintf(buffer, sizeof(buffer), "%02d%%", aht20_data.humidity);
  display_draw_text(buffer, ALIGN_RIGHT, 1, 63, 55);

  snprintf(buffer, sizeof(buffer), "%02dhPa", bmp280.pressure / 100);
  display_draw_text(buffer, ALIGN_RIGHT, 1, 127, 55);


  /*
  display.setCursor(0, 54);
  display.setTextSize(1);
  display.print(F("12V:"));
  display.print(hardware.vin_mV / 1000, 1);
  display.print(bmp280.temperature / 100);
  display.print(F(","));
  display.print((bmp280.temperature % 100) / 10);
  display.print(F("C"));

  display.setCursor(63, 54);
  display.setTextSize(1);
  display.print(bmp280.pressure / 100);
  display.print(F(","));
  display.print((bmp280.pressure % 100) / 10);
  display.print(F("hPa"));

  /*
  display.setCursor(0, 54);
  display.setTextSize(1);
  display.print(F("12V:"));
  display.print(hardware.vin_mV / 1000, 1);
  display.print(F("."));
  display.print(hardware.vin_mV % 1000, 1);

  display.setCursor(64, 54);
  display.print(F("5V:"));
  display.print(hardware.vsystem_mV / 1000, 1);
  display.print(F("."));
  display.print(hardware.vsystem_mV % 1000, 1);
  */
}

void display_init() {
  // OLED pins
  //pinMode(OLED_DC_PIN, OUTPUT);
  //pinMode(OLED_CS_PIN, OUTPUT);
  //pinMode(OLED_RES_PIN, OUTPUT);


  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  if (!display.begin(SSD1306_SWITCHCAPVCC)) {
    Serial.println(F("SSD1306: Fail"));
    return;
  }

  display.cp437(true);
  display.clearDisplay();
  display.drawPixel(100, 10, SSD1306_WHITE);
  display.display();
  display.dim(false);

  Serial.println(F("SSD1306: OK"));
}

void display_update() {
  if (update_flags == 0) {
    // No update needed
    return;
  }

  display_render();

  display.display();
  update_flags = 0;
}

void display_mark_update(uint8_t flag) {
  // Set the corresponding bit in the screen update flags
  update_flags |= flag;
}
