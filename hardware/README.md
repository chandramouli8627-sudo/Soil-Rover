# Hardware

## Pin connections (from the firmware)

| ESP32 pin | Connects to |
| --- | --- |
| 34 | Soil moisture sensor (analog) |
| 35 | Water level sensor (analog) |
| 5 | Ultrasonic TRIG |
| 18 | Ultrasonic ECHO |
| 19 | Probe servo signal |
| 23 | Pump relay (active HIGH) |
| 26, 27 | L298N IN1, IN2 (left motors) |
| 16, 17 | L298N IN3, IN4 (right motors) |

## Parts

| Part | Quantity | Notes |
| --- | --- | --- |
| ESP32 development board | 1 | |
| L298N motor driver | 1 | Keep ENA and ENB jumpers on |
| DC geared motors and wheels | 4 | Two per side |
| Soil moisture sensor | 1 | |
| Water level sensor | 1 | |
| Ultrasonic sensor | 1 | Model to be confirmed |
| Servo | 1 | Moves the soil probe |
| Relay module and water pump | 1 each | |
| Water tank, chassis, power supply | | Details to be added |

## Wiring cautions

- If the ultrasonic sensor is a 5 V HC-SR04, put a voltage divider on ECHO. ESP32 pins take 3.3 V.
- Connect all grounds together.
- Do not power the motors, servo or pump from ESP32 pins.
