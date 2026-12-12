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
