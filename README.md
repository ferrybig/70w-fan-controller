# Arduino Simple Fan Controller

A PlatformIO project for Arduino Uno that implements an intelligent fan controller with sensor monitoring, real-time clock, and OLED display.

## Features

- Potentiometer-based fan speed control with auto-calibration
- Real-time environmental monitoring (temperature, humidity, pressure)
- DS3231 RTC with battery backup for timekeeping
- 128x64 SPI OLED display for status information
- Fan tachometer (RPM) monitoring
- Input voltage monitoring
- USB power detection
- Auxiliary fan output control
- Serial command interface for configuration
- Multiple fan modes: Auto, Off, On, Safe Mode
- EEPROM calibration storage

## Hardware Components

### Sensors

- **AHT20**: Temperature and humidity sensor (I2C, 0x38)
- **BMP280**: Barometric pressure sensor (I2C, 0x77)
- **DS3231**: Real-time clock module (I2C, 0x68)
- **AT24C32**: EEPROM on RTC module (I2C, 0x57)

### Display

- **SSD1306**: 128x64 OLED display (SPI interface)

### Inputs

- **Potentiometer**: Pin A1 (PC1) - Fan speed control
- **USB Sense**: Pin 12 (PB4) - Detects USB power
- **Voltage Sense**: Pin A0 (PC0) - Input voltage monitoring
- **RTC Alarm**: Pin A3 (PC3) - RTC alarm interrupt
- **Fan Tachometer**: Pin 5 (PD5) - Fan RPM counting (Timer1 T1 input)

### Outputs

- **Fan PWM**: Pin 3 (PD3) - Main fan control (Timer2 OC2B, 100Hz PWM)
- **Auxiliary Fan**: Pin 8 (PB0) - Secondary fan control
- **OLED Pins**: Pins 9, 10, 13, 11 (DC, CS, SCK, MOSI) + Pin 5 (Reset)

## Pin Configuration

| Pin | Function | Type | Details |
|-----|----------|------|---------|
| A0 (PC0) | Voltage Sense | Analog Input | Input voltage monitoring |
| A1 (PC1) | Potentiometer | Analog Input | Fan speed control |
| A3 (PC3) | RTC Alarm | Digital Input | DS3231 alarm interrupt |
| 3 (PD3) | Fan PWM | PWM Output | 100Hz PWM, 15-90% duty cycle |
| 5 (PD5) | Fan Tachometer | Counter Input | Timer1 external clock input |
| 8 (PB0) | Aux Fan | Digital Output | Auxiliary fan control |
| 9 (PB1) | OLED DC | Digital Output | Display data/command select |
| 10 (PB2) | OLED CS | Digital Output | Display chip select |
| 11 (PB3) | OLED MOSI | SPI Output | Hardware SPI data |
| 12 (PB4) | USB Sense | Digital Input | USB power detection (active LOW) |
| 13 (PB5) | OLED SCK | SPI Output | Hardware SPI clock |
| A4 (SDA) | I2C Data | I2C | Sensors and RTC communication |
| A5 (SCL) | I2C Clock | I2C | Sensors and RTC communication |

## Usage

1. Upload the code to your Arduino Uno using `make upload`
2. Open Serial Monitor at 115200 baud for debugging and commands
3. Adjust the potentiometer to control fan speed in Auto mode
4. Use serial commands to configure the system (see Serial Commands section)

## Build and Upload

This project uses a Makefile for easy building and uploading. The Makefile automatically creates a Python virtual environment and installs PlatformIO.

### Available Commands

- `make setup` - Create virtual environment and install PlatformIO
- `make build` - Build the project (default target)
- `make upload` - Build and upload firmware to device
- `make monitor` - Open serial monitor (115200 baud)
- `make clean` - Clean build files

## Serial Commands

Commands can be sent via the serial monitor at 115200 baud.

## Technical Details

### PWM Configuration

- **Timer**: Timer2
- **Output Pin**: Pin 3 (OC2B)
- **Mode**: Fast PWM
- **Frequency**: 100Hz
- **Prescaler**: 1024
- **TOP Value**: 155
- **Duty Cycle Range**: 15% (min) to 90% (max)

### Tachometer Configuration

- **Timer**: Timer1
- **Input Pin**: Pin 5 (T1)
- **Mode**: External clock, falling edge
- **Sampling**: 100ms intervals
- **Smoothing**: 20-sample moving average
- **Calculation**: 2 pulses per revolution

### Memory Usage

- **RAM**: Approximately 37-38% (772 bytes / 2048 bytes)
- **Flash**: Approximately 90% (29,200+ bytes / 32,256 bytes)
