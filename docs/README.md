# Docs

## How the rover works

1. Drives forward for 4 seconds.
2. Stops and lowers the probe; reads moisture after 5 seconds.
3. Raises the probe (stop lasts 8.5 seconds in total).
4. Pauses 1 second, running the pump for 1 second if the soil is below 25% and the tank has water.
5. Repeats.

It stops for obstacles within 10 cm (checked once a second). The dashboard can also stop the rover when the tank is empty.

## Dashboard

Join the rover's Wi-Fi and open http://192.168.4.1 (the address is also printed on the Serial Monitor at 115200 baud).

## Calibration

| Setting | Current value | How to set it |
| --- | --- | --- |
| `DRY_VALUE` | 3175 | Raw reading in dry soil |
| `WET_VALUE` | 1290 | Raw reading in wet soil |
| `MOISTURE_THRESHOLD` | 25 | Water below this percentage |
| `WATER_LEVEL_THRESHOLD` | 1000 | A value between the empty and full readings |

## System overview

| Unit | Parts | Job |
| --- | --- | --- |
| Sensing | Soil moisture, water level and HC-SR04 sensors | Reads soil, tank and obstacles |
| Control | ESP32 | Processes readings and runs the dashboard |
| Movement | L298N and four geared motors | Drives the rover forward |
| Watering | Relay and 5V pump | Waters dry soil |
| Probe | SG90 servo | Lowers and raises the moisture sensor |

## Applications

Small farm plots, greenhouses, home gardens, nurseries and research prototypes.

## Limitations

- Battery life and tank size limit running time
- Moisture readings vary with soil type, so calibration is needed
- Uneven or muddy ground can be difficult
- The electronics are not protected against rain
- The rover only drives forward; it cannot steer around obstacles

## Future scope

- Turning and obstacle avoidance
- GPS navigation
- Data logging
- Soil temperature, pH and nutrient sensors
- Solar charging
- Collecting physical soil samples

