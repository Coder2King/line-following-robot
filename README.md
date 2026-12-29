# Line-following robot

An Arduino robot that follows a line, stops at workstations and clears obstacles with a servo arm. Group project by a team of five for Embedded Systems at Universiti Teknologi Malaysia, 2026.

**My part:** programming. Teammates did other parts of the design, including the circuit board and mechanical work, which are not included.

## What the code does

- Calibrates four infrared sensors at start-up, or skips this with a second button press
- Follows the line, with separate handling for small corrections and sharp turns
- Stops when all four sensors see a workstation marker, and counts laps
- Stops within 15 cm of an obstacle, sweeps the servo arm to clear it, and counts it
- Shows its state on a 7-segment display

## Build

`platformio.ini` has the final program and a small test for each part:

```
pio run -e final_robot
pio run -e test_ir
```

**Hardware:** ATmega328P (Arduino Uno), L293D motor driver, four infrared sensors, ultrasonic sensor, servo, 7-segment display with a shift register.
