#include "fan_control.h"
#include "display.h"

// Global variables
uint8_t fanSpeedHistory[20] = {0};
uint8_t fanSpeedIndex = 0;
uint32_t lastUpdateTime = 0;

struct fan_state fan;

void fan_init() {
  fan.rpm = 0;
  fan.currentFanMode = FAN_MODE_INIT;
  fan.fanValue = 0;

  pinMode(AUX_OUT_PIN, OUTPUT);
  pinMode(FAN_OUT_PIN, OUTPUT);
  pinMode(FAN_TACH_PIN, INPUT);

  // Set AUX fan off by default (LOW with pullup)
  digitalWrite(AUX_OUT_PIN, LOW);

  cli();
  // Configure Timer2 for 100Hz PWM on pin 3 (OC2B)
  // Pin 3 is connected to Timer2 OC2B
  // Set Timer2 to Fast PWM mode
  TCCR2A = (1 << COM2B1) | (1 << WGM21) | (1 << WGM20);
  TCCR2B = (1 << WGM22) | (1 << CS22) | (1 << CS21) | (1 << CS20); // Add WGM22
  // Calculate for 100Hz: 16MHz / (1024 * 100Hz) = 156.25
  // OCR2A = (16MHz / (prescaler * frequency)) - 1
  // For 100Hz with prescaler 1024: OCR2A = 156 - 1 = 155
  OCR2A = 155; // TOP value for ~100Hz
  OCR2B = 0;   // Start with 0% duty cycle

  // Configure Timer1 for counting fan tachometer pulses on T1 (pin 5)
  // Set Timer1 to external clock mode, count on falling edge of T1
  TCCR1B = (1 << CS12) | (1 << CS11); // External clock on T1 pin, falling edge
  TCNT1 = 0; // Clear counter
  sei();

  Serial.println(F("Fan: OK"));
}

void fan_setDutyCycle(uint8_t value) {
  Serial.print(F("Fan duty cycle set to "));
  Serial.print(value);
  Serial.print(F("/"));
  Serial.println(FAN_VALUE_RANGE);

  if (value == 0) {
    // 0% - turn off PWM completely
    TCCR2A &= ~(1 << COM2B1); // Disconnect OC2B
    OCR2B = 0;
    digitalWrite(FAN_OUT_PIN, LOW);
  } else {
    OCR2B = value + FAN_MIN_VALUE;
    TCCR2A |= (1 << COM2B1); // Connect OC2B for PWM
  }
  if (value > 20) {
    digitalWrite(AUX_OUT_PIN, HIGH); // Turn AUX fan on
  } else {
    digitalWrite(AUX_OUT_PIN, LOW); // Turn AUX fan off
  }
}
void fan_update() {
  // Use lastUpdateTime to limit speed readout to exactly 0.1s
  uint32_t currentTime = millis();
  if (currentTime - lastUpdateTime >= 100) {
    lastUpdateTime += 100;

    // Read Timer1 counter for tachometer pulses
    cli();
    uint16_t pulseCount = TCNT1;
    TCNT1 = 0; // Reset counter
    sei();

    // Store pulses in circular buffer
    fanSpeedHistory[fanSpeedIndex] = pulseCount > 255 ? 255 : (uint8_t)pulseCount;
    if (++fanSpeedIndex >= sizeof(fanSpeedHistory)) {
      fanSpeedIndex = 0;
    }
    uint32_t sum = 0;
    for (uint8_t i = 0; i < sizeof(fanSpeedHistory); i++) {
      sum = sum + fanSpeedHistory[i];
    }
    // 600 samples to fill in a minute, the fan gives 2 pulses per rotation, the right side divides is a known whole number
    uint16_t newRpm = sum / (600 * 2 / sizeof(fanSpeedHistory));
    if (newRpm != fan.rpm) {
      fan.rpm = newRpm;
      display_mark_update(SCREEN_UPDATE_FAN);
    }
    if (fan.currentFanMode == FAN_MODE_INIT) {
      // If fan was spinning during init, go to safe mode
      fan.currentFanMode = fan.rpm == 0 ? FAN_MODE_AUTO : FAN_MODE_SAFE_MODE;
      fan_set_speed();
    }
  }
}

void fan_set_speed() {
  uint8_t desiredValue = 0;
  switch(fan.currentFanMode) {
    case FAN_MODE_AUTO:
      // Use potentiometer value
      desiredValue = hardware.value;
      break;
    case FAN_MODE_OFF:
      desiredValue = 0;
      break;
    case FAN_MODE_ON:
      desiredValue = FAN_VALUE_RANGE;
      break;
    case FAN_MODE_INIT:
      // During init, wait until we observed the fan is stopped
      desiredValue = 0;
      break;
    case FAN_MODE_SAFE_MODE:
      // During safe mode, wait till the potentiometer gets to 0 before resuming control
      if (hardware.value == 0) {
        fan.currentFanMode = FAN_MODE_AUTO;
        desiredValue = 0;
      } else {
        desiredValue = 0;
      }
      break;
  }
  if (desiredValue != fan.fanValue) {
    fan.fanValue = desiredValue;
    fan_setDutyCycle(desiredValue);
  }
}

void fan_set_mode(enum FanMode mode) {
  fan.currentFanMode = mode;
  fan_set_speed();
}