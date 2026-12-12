# Code

Firmware for the ESP32 is in `soil_rover/`.

## Upload to the board

1. Install the Arduino IDE and the **esp32** board package (by Espressif).
2. Install the **ESP32Servo** library from the Library Manager.
3. In `soil_rover/`, copy `secrets.h.example` to `secrets.h` and set your Wi-Fi password.
4. Open `soil_rover/soil_rover.ino`, select your ESP32 board and port, then upload.

**Lift the wheels off the ground first.** The rover starts driving as soon as it boots.
