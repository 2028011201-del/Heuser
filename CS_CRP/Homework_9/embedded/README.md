# Homework 10 — I2C Smart Room Monitor

This folder contains the Wokwi ESP32 Arduino project files.

## Files
- `diagram.json`: ESP32 and four I2C modules with shared SDA/SCL wiring.
- `sketch.ino`: I2C scanner, address-clash solution, MPU6050 tilt reader, OLED graph, DS1307 clock and Serial Monitor output.
- `libraries.txt`: Arduino libraries loaded by Wokwi.
- `plan.txt`: project plan, pin table, idea and milestones.

## Address plan
- LCD1602: 0x27
- SSD1306 OLED: 0x3C
- DS1307 RTC: 0x68
- MPU6050: 0x69 (AD0 connected to 3.3V)

All four devices share GPIO 21 (SDA) and GPIO 22 (SCL).

## Open in Wokwi
Create a new ESP32 Arduino project at https://wokwi.com/esp32, then replace its diagram.json and sketch.ino with these files and add libraries.txt. Start the simulation and inspect the Serial Monitor. Save the project and use Wokwi's Share button to create a public link.

The public share link and a real screenshot of the running simulation must be added to the website after the project is saved and tested in Wokwi.
