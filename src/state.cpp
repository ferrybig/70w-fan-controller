#include "state.h"
#include "hardware.h"
#include "fan_control.h"
#include "rtc_manager.h"
#include "config.h"


void state_init() {
	// Initialize fan control.
	// this is done early, so we can catch the situation
	// where the fan is currently still spinning (note that this means we browned
	// out the power recently, so we want to go into a safe mode)
	fan_init();

	// Initialize hardware
	hardware_init();

	// Initialize display
	display_init();

	// Initialize RTC
	rtc_init();

	// Initialize serial command processor
	serial_init();

	// Initialize AHT20 sensor
	aht20_init();

	// Initialize BMP280 sensor
	bmp280_init();

	Serial.println(F("System: Ready!"));
}

void state_update() {
	static uint32_t lastUpdateTime = 0;
	static uint8_t state_update_tick = 0xff;
	static uint8_t state_update_subtick = 0;

	fan_update();

	uint32_t currentTime = millis();
	if (currentTime - lastUpdateTime >= 10) {
		lastUpdateTime = currentTime;
		hardware_update_input();
		serial_update();
		if (state_update_subtick == 0) {
			state_update_subtick = 1;
			state_update_tick++;
		}
	}
	if (state_update_subtick != 0) {

	    //Serial.println("Tick: " + String(state_update_tick) + " Subtick: " + String(state_update_subtick));
		switch (state_update_subtick) {
			case 1:
				rtc_update();
				state_update_subtick = 2;
				break;
			case 2:
				hardware_update_side_measurements();
				state_update_subtick = 3;
				break;
			case 3:
				aht20_update(state_update_tick);
				state_update_subtick = 4;
				break;
			case 4:
				bmp280_update(state_update_tick);
				state_update_subtick = 5;
				break;
			default:
				display_update();
				state_update_subtick = 0;
				break;
		}
	}
}
