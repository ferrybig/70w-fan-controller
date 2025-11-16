#ifndef DISPLAY_H
#define DISPLAY_H

#include "config.h"
#include "state.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// Display object
extern Adafruit_SSD1306 display;

// Function declarations
void display_init();
void display_update();
void display_mark_update(uint8_t flag);

#endif