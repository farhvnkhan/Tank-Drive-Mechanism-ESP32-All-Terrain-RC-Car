# ESP32 tank drive RC car

An RC car that steers like a tank. No servo, just a left and a right motor running at different speeds. Push the sticks in opposite directions and it spins on the spot.

There's one ESP32 in the remote and one in the car, and they talk over ESP-NOW, so no router. It's written in C with ESP-IDF 5.3.

The code I had here before was made for my own car, and I never updated it on GitHub when I changed things on the real one. This version is cleaned up so anyone can use it. I've only run it in an emulator so far, not on a car, so keep the wheels off the ground the first time.

## Wiring

| | GPIO |
|---|---|
| Left stick | 34 |
| Right stick | 35 |
| Left motor (IN1, IN2, ENA) | 25, 27, 26 |
| Right motor (IN3, IN4, ENB) | 14, 33, 32 |

The sticks go on the remote and the motor driver (any H-bridge with these pins) goes on the car. Power the sticks from 3.3 V, since 5 V can kill the ESP32's inputs. The ESP32, driver and battery need a shared ground.

These pins are for the original ESP32, not the S3 or C3.

## Flashing

In the ESP-IDF PowerShell, with the car's board plugged in:

```
cd receiver
idf.py set-target esp32
idf.py build flash
```

Then the same in `transmitter` with the other board.

If a motor spins the wrong way, swap its two wires. And if you build two of these, change the MAC addresses at the top of both `main.c` files, or one remote will drive both cars.

## Notes

The remote sends both speeds (-255 to 255) every 50 ms. If the car hears nothing for half a second, it stops. Small stick movements are ignored because cheap joysticks never sit exactly in the middle.

It still uses the old ADC driver, which is deprecated. I'll get to that.

This is a practice project, so expect changes.
