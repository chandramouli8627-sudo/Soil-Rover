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
| Capacitive soil moisture sensor (HW-390) | 1 | Powered from ESP32 3.3V |
| Water level sensor | 1 | Powered from ESP32 3.3V |
| HC-SR04 ultrasonic sensor | 1 | |
| SG90 servo | 1 | Moves the soil probe |
| Relay module | 1 | Switches the pump |
| Water pump | 1 | 5V, powered by the power bank through the relay |
| Water tank | 1 | 3-inch pipe, closed at one end |
| Push switch | 1 | On/off |
| 5V power bank | 1 | Powers the ESP32 and 5V parts |
| 18650 Li-ion cells | 2 | Motor power, about 7.4V |

## Power

| Source | Powers |
| --- | --- |
| 5V power bank | ESP32 (VIN pin), servo, HC-SR04, relay module and water pump |
| 7.4V Li-ion batteries | L298N motor driver |
| ESP32 3.3V pin | Soil moisture and water level sensors |

The push switch turns off the L298N only.

## Wiring cautions

- The HC-SR04 ECHO pin outputs 5V. Keep the voltage divider (1 kOhm and 2.2 kOhm) before GPIO 18.
- Connect the grounds of the ESP32, power bank and batteries together.
- Do not power the motors, servo or pump from ESP32 pins.

## Wiring diagram

![Soil Rover wiring diagram](wiring-diagram.jpg)

Note: the diagram shows a buck converter design. The rover currently uses the power setup in the table above.
