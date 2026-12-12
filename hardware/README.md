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
| 4-wheel chassis kit with DC geared motors | 1 | Ready-made; two motors per side |
| Capacitive soil moisture sensor | 1 | Powered from ESP32 3.3V |
| Water level sensor | 1 | Powered from ESP32 3.3V |
| HC-SR04 ultrasonic sensor | 1 | |
| Servo | 1 | Moves the soil probe |
| Relay module | 1 | Switches the pump |
| Water pump | 1 | 5V, powered by the power bank |
| Water tank | 1 | 3-inch pipe, closed at one end |
| Push switch | 1 | On/off |

## Power

| Source | Powers |
| --- | --- |
| 5V power bank | Water pump and 5V side of the circuit |
| 7.4V Li-ion batteries | L298N motor driver (chassis) |
| ESP32 3.3V pin | Soil moisture and water level sensors |

## Wiring cautions

- The HC-SR04 ECHO pin outputs 5V. Use a voltage divider (1 kΩ and 2 kΩ) before GPIO 18.
- Connect the grounds of the ESP32, power bank and Li-ion battery together.
- Do not power the motors, servo or pump from ESP32 pins.
