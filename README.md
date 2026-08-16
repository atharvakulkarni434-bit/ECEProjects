# Bank Robbery — Interactive Two-Stage Arcade Game

An embedded systems arcade game built on a microcontroller with a 4D Systems LCD display, physical pushbuttons, and a NeoPixel LED. Built as the final project for ECE 1100 (Georgia Tech).

Players first memorize and input a directional code to crack a safe, then move into a fast-paced reaction "shootout" phase to escape the police.

## How it works

The game runs as two concurrent, non-blocking phases:

- **Robbery phase (safe-crack):** The player must memorize and re-enter a randomized directional code (UP/DOWN/LEFT/RIGHT) within a shrinking time limit. A NeoPixel LED fades in real time to visually indicate the time remaining.
- **Chase phase (shootout):** A fast-paced reaction sequence where the player aims a crosshair to "shoot" spawning police targets before losing all health.

Both phases run on non-blocking timers rather than `delay()`, so LED fading, enemy spawn timing, and input polling all happen concurrently without stalling the game loop.

## Technical details

- **Display:** 4D Systems LCD (Goldelox), driven over serial to render custom graphics (money bag, crosshairs, UI text)
- **Input:** Physical pushbuttons (up/down/left/right/center/confirm), with custom debounce and hold-to-select logic for directional input
- **Feedback:** Adafruit NeoPixel LED used as a real-time timer and player-health indicator
- **Timing:** Non-blocking millis()-based timers for concurrent game state management (LED fades, enemy cooldowns, phase transitions)

## Challenges solved

- Hold-to-select directional input detection (avoiding false/double triggers on the pushbuttons)
- Enemy spawn sequencing during the chase phase
- Running LED feedback and game logic concurrently without a blocking main loop

## Files

| File | Description |
|---|---|
| `bank_robbery.ino` | Full game source — safe-crack phase, chase phase, display/LED/input handling |

## Platform

- Arduino-compatible microcontroller
- 4D Systems Goldelox LCD (128x128, RGB565)
- Adafruit NeoPixel (single LED)
- Language: C++ (Arduino)
