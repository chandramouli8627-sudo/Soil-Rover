# Soil-Rover

**By Chandramouli S** and team

An autonomous rover platform for in-field soil monitoring and data collection to support precision agriculture.

![Soil Rover](docs/images/soil-rover.jpg)

## Why this project

Checking soil and watering by hand takes time and effort, and watering everything equally wastes water. Soil Rover moves from spot to spot, measures soil moisture and waters only where the soil is dry. It is a low-cost prototype for gardens, nurseries and small farm plots.

## Features

- Drives, stops and probes the soil automatically
- Waters dry soil with a small pump
- Stops for obstacles and blocks the pump when the tank is empty
- Web dashboard served by the ESP32 over its own Wi-Fi

## Dashboard

<img src="docs/images/dashboard.png" alt="Soil Rover web dashboard" width="300">

## Folders

| Folder | What goes there |
| --- | --- |
| `code/` | Firmware and software |
| `hardware/` | Wiring diagrams, parts list, CAD files |
| `docs/` | Reports, notes, test results |

## Getting started

```bash
git clone https://github.com/chandramouli8627-sudo/Soil-Rover.git
cd Soil-Rover
```
### Run it on the rover

1. In `code/soil_rover/`, copy `secrets.h.example` and name the copy `secrets.h`.
2. Open `secrets.h` and set your own Wi-Fi password (at least 8 characters).
3. Follow the [upload steps](code/README.md) to flash the ESP32.
   
See [CONTRIBUTING.md](CONTRIBUTING.md) for how the team works together.

## Team

Fifth-semester mini project (BEC586), Electronics and Communication Engineering, S.J.M. Institute of Technology, Chitradurga (2026-2027).

- Chandramouli S
- Mohamed Maaz F
- Amith S
- Darshan M
