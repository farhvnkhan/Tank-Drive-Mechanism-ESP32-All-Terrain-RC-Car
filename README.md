# Tank-Drive-Mechanism-ESP32-All-Terrain-RC-Car

Code for an RC car that steers like a tank. There's no steering wheel or servo: the left and right motors run separately, so you turn by driving one side faster than the other. Run them in opposite directions and it spins on the spot.

It uses two ESP32s, one in the remote and one in the car, talking over ESP-NOW (no router needed). Written in C with ESP-IDF.

This is a practice project, and I'll keep improving it as I learn.

## About this version

I first wrote this for my own car. The code was set up for my exact build, and I changed things along the way without updating them here, so the old upload didn't match what was on the car. This version is cleaned up for anyone who wants to use it.

I've only tested it in an emulator so far, not on a real car. If you try it on yours, open an issue and tell me how it went.

## How it works

**Transmitter:** reads two analogue inputs, one per side, and turns each into a speed from -255 (full reverse) to 255 (full forward). Speeds under 25 count as stopped, so a stick that isn't perfectly centred doesn't make the motors creep. It sends both speeds to the car every 50 ms.

**Receiver:** gets the two speeds and drives the motors through an H-bridge. The sign sets the direction and the size sets the PWM duty (8-bit, 1 kHz). If nothing arrives for half a second, the car stops.

## Pins

| Board | Signal | GPIO |
|---|---|---|
| Transmitter | Left input | 34 |
| Transmitter | Right input | 35 |
| Receiver | Left motor IN1 / IN2 / ENA | 25 / 27 / 26 |
| Receiver | Right motor IN3 / IN4 / ENB | 14 / 33 / 32 |

## Use it yourself

You'll need two original ESP32 boards (not the S3 or C3, the pins are different), two joysticks or potentiometers, an H-bridge motor driver, two DC motors and a battery for the motors. You also need [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/v5.3.2/esp32/get-started/) installed. I built it with 5.3.

**1. Wire it up** using the pin table above. Power the joysticks from 3.3 V, not 5 V, or you can damage the ESP32's inputs. On the car, connect the grounds of the ESP32, the motor driver and the battery together. If your driver has jumpers on ENA and ENB, take them off.

**2. Get the code.** On Windows, open **ESP-IDF PowerShell** from the Start menu (it comes with ESP-IDF) and type everything there. A normal PowerShell window usually won't find `idf.py`. On Linux or Mac, use a terminal where you've run ESP-IDF's `export.sh`.

```
git clone https://github.com/farhvnkhan/Tank-Drive-Mechanism-ESP32-All-Terrain-RC-Car.git
cd Tank-Drive-Mechanism-ESP32-All-Terrain-RC-Car
```

**3. Flash the car**, with its ESP32 plugged in:

```
cd receiver
idf.py set-target esp32
idf.py build flash
```

**4. Flash the remote.** Unplug the car's board, plug in the other ESP32, then:

```
cd ../transmitter
idf.py set-target esp32
idf.py build flash
```

The commands are the same in PowerShell, Linux and Mac. If your board isn't found, add its port, like `idf.py -p COM3 flash` on Windows. Device Manager lists it under "Ports (COM & LPT)". If Windows complains that a path is too long, move the folder to something short like `C:\rc`, delete the `build` folders and try again.

**5. Try it with the wheels off the ground.** Both sticks forward should turn both sides forward. If one side runs backwards, swap that motor's two wires.

### Things you may want to change

| What | Where |
|---|---|
| Motor pins | The `#define` lines at the top of `receiver/main/main.c` |
| How long the car waits before stopping | `SIGNAL_TIMEOUT_MS` in the same file |
| Dead zone | `DEAD_ZONE` in `transmitter/main/main.c` |
| MAC addresses | `myMac` in both files. `receiverMac` in the transmitter has to match the car's `myMac` |

Change the MAC addresses if two of these cars will be running near each other, otherwise both will listen to the same remote.

If nothing moves, run `idf.py monitor` in the folder of the board you have plugged in. Start-up errors show up there.

## Still to do

- Test this version on a real car, mainly the stop on signal loss and the dead zone.
- Move to the newer ADC driver. The one I'm using is deprecated.
