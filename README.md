# Tank-Drive-Mechanism-ESP32-All-Terrain-RC-Car

Code for an RC car that steers like a tank. There's no steering wheel or servo: the left and right motors run separately, so you turn by driving one side faster than the other. Run them in opposite directions and it spins on the spot.

It uses two ESP32s, one in the remote and one in the car, talking over ESP-NOW (no router needed). Written in C with ESP-IDF.

This is a practice project, and I'll keep improving it as I learn.

## How it works

**Transmitter:** reads two analogue inputs, one per side, and turns each into a speed from -255 (full reverse) to 255 (full forward). It sends both speeds to the car every 50 ms.

**Receiver:** gets the two speeds and drives the motors through an H-bridge. The sign sets the direction and the size sets the PWM duty (8-bit, 1 kHz).

## Pins

| Board | Signal | GPIO |
|---|---|---|
| Transmitter | Left input | 34 |
| Transmitter | Right input | 35 |
| Receiver | Left motor IN1 / IN2 / ENA | 25 / 27 / 26 |
| Receiver | Right motor IN3 / IN4 / ENB | 14 / 33 / 32 |

The MAC addresses are set in the code. If you change the receiver's, change `receiverMac` in the transmitter as well.

## Still to fix

- If the signal drops, the car keeps doing the last thing it was told. It should stop.
- There's no dead zone, so a stick that isn't perfectly centred can make the motors creep.
