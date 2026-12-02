# ESP32 Workbench Monitor with Web Bluetooth

## About this project
This project is an IoT workbench monitor. Desired function include the following:

- Record temperature and humidity
- Check for light
- Check for motion and if someone is standing nearby
- Wirelessly control a bench lamp with magnifier
- Wirelessly control a DIY fume extractor

I am using the following peripherals:

- LM737 Photosensitive Resistor Module
- DHT22 Temperature and Humidity Sensor
- HC-SR501  Passive Infrared Sensor
- VL53L0X Time of Flight Sensor
- 2 Channel Relay Module

The libraries I used include the following

-  Adafruit ST7735 Library
-  Adafruit_VL53L0X Library
-  DHT Sensor Library

My future plans include

- Add a 12V power source with a 12:5 buck converter
- Run a 12V lamp through Relay #0
- Run a 12V PWM fan through Relay #1
- Flash LED pin when someone is close
- Enclose in a 3D printed module

This repository connects an ESP32 workbench monitor to a browser dashboard over Bluetooth Low Energy (BLE). The ESP32 sends live sensor readings to the webpage, and the webpage sends commands that toggle the existing `run_relay0` and `run_relay1` automation flags.

## What ChatGPT changed

- Added an ESP32 BLE GATT server using the service and characteristic UUIDs already defined by the webpage.
- Added a compact JSON sensor notification after each existing loop cycle.
- Added BLE command handling for `TOGGLE_RELAY0` and `TOGGLE_RELAY1`.
- Added dashboard spaces for temperature, humidity, light, motion, distance, and potentiometer readings.
- Added a Celsius/Fahrenheit selector.
- Added separate controls and status displays for both relay automation flags.
- Moved the relay outputs from GPIO 19/18 to GPIO 25/27 to avoid the ESP32's default SPI pins.
- Removed the stale `pinMode(button, ...)` call because the updated firmware no longer defines a button pin.
- Closed two incomplete `else` blocks in the supplied firmware so its existing relay logic compiles and remains independent.
- Preserved the original sensor-read order and relay-control order. The buttons enable or disable the existing automation logic; they do not directly force a relay output state.

## Pinout

| Function | ESP32 GPIO | Notes |
| --- | ---: | --- |
| DHT22 data | 32 | General-purpose digital I/O |
| PIR sensor | 33 | General-purpose digital input |
| Light sensor | 26 | General-purpose digital input |
| Status LED | 13 | General-purpose digital output |
| Relay 0 | 25 | Moved off default SPI pins |
| Relay 1 | 27 | Moved off default SPI pins |
| Potentiometer | 34 | Input-only ADC pin |
| VL53L0X SDA | 21 | ESP32 default I2C SDA |
| VL53L0X SCL | 22 | ESP32 default I2C SCL |

This layout avoids the flash pins (GPIO 6–11), USB/programming UART pins (GPIO 1/3), default VSPI pins (GPIO 18/19/23), default I2C pins for non-I2C devices (GPIO 21/22), and common boot-strapping pins.

## BLE interface

| Purpose | UUID |
| --- | --- |
| Dashboard service | `3ff2cc31-1d89-4f95-8f77-2153875a92a2` |
| Sensor data (read/notify) | `be8a533f-24a5-4d11-9765-03299dea1b00` |
| Commands (write) | `25f7e02b-64e4-4ca3-ab6c-b32aed2e8c04` |

The sensor characteristic sends JSON with these abbreviated fields:

| Field | Meaning |
| --- | --- |
| `t`, `f` | Temperature in Celsius and Fahrenheit |
| `h` | Relative humidity percentage |
| `l` | Light sensor state |
| `m` | PIR motion state |
| `d` | Distance in millimeters, or `-1` when out of range |
| `p` | Potentiometer ADC value |
| `r0`, `r1` | Current `run_relay0` and `run_relay1` values |

## Running the project

1. Install the Adafruit GFX, ST7735/ST7789, VL53L0X, DHT, BusIO, and Unified Sensor libraries in Arduino IDE.
2. Select a classic ESP32 board that supports Bluetooth Classic and BLE, then compile and upload `ecen100_final_code.ino`.
3. Serve `index.html` from HTTPS or localhost. Web Bluetooth requires a secure browser context.
4. Open the page in a Web Bluetooth-compatible desktop browser such as Chrome or Edge.
5. Select **Connect to ESP32**, choose **Hyrum's IoT Workbench**, and approve the connection.

The firmware was compiled with Arduino CLI 1.6.0 and ESP32 core 3.3.13. It used 1,176,680 bytes (89%) of flash and 44,452 bytes (13%) of dynamic memory on the generic `esp32:esp32:esp32` target.

## Hardware note

The relay module is treated as active-low by the existing firmware. Confirm the module's input polarity and safe power wiring before connecting a lamp or fume extractor. Physical BLE pairing and sensor/relay behavior require the actual ESP32 hardware and were not exercised in the cloud build environment.
