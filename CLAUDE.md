# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build & Flash Commands

```bash
pio run                        # compile
pio run -t upload              # compile + flash via USB
pio device monitor             # serial monitor at 115200 baud
pio run -t upload && pio device monitor   # flash then monitor
```

The ESP32-S2 Mini uses USB CDC (not UART), so the port is typically `/dev/tty.usbmodem*` on macOS. If the device is not detected, hold the BOOT button while connecting.

## Hardware & Pinout

| Component | ESP32-S2 Mini pin | Notes |
|-----------|-------------------|-------|
| OLED SDA | GPIO 33 | I2C, 0x3C |
| OLED SCL | GPIO 35 | I2C |
| TTP223 OUT | GPIO 12 | Digital active-HIGH |
| TP4056 CHRG | — | Disabled (see below) |
| TP4056 STDBY | — | Disabled (see below) |

```
ESP32-S2 Mini              SSD1306 OLED (128×32)
──────────────             ─────────────────────
3V3  ──────────────────── VCC
GND  ──────────────────── GND
GPIO 33 (SDA) ─────────── SDA
GPIO 35 (SCL) ─────────── SCL

                           TTP223
                           ──────
3V3  ──────────────────── VCC
GND  ──────────────────── GND
GPIO 12 ────────────────── OUT

                           TP4056
                           ──────
5V (USB) ───────────────── IN+
GND  ──────────────────── IN−
Battery+ ───────────────── B+
Battery− ───────────────── B−
TP4056 OUT+ ────────────── ESP32-S2 Mini 5V/BAT
```

**TP4056 CHRG/STDBY pins:** These float to ~VBAT (4.2 V) when inactive — unsafe for direct 3.3 V GPIO. Both are disabled by default (`PIN_CHRG -1`, `PIN_STDBY -1` in `config.h`). Enable only with a 10 kΩ pull-down or a level-shifter.

**IDE false positives:** Clang/IntelliSense reports `Arduino.h not found` and undeclared identifiers (`Serial`, `LOW`, etc.) because PlatformIO headers are not on the system include path. These are harmless — `pio run` resolves them correctly.

## Architecture

All configuration (pins, I2C address, timing constants) lives in `include/config.h`. Change hardware layout there only.

### State machine (`src/main.cpp`)

`loop()` runs a single flat state machine at ~20 fps (`RENDER_INTERVAL 50 ms`). States are an enum: `IDLE → HAPPY → IDLE`, `IDLE → SLEEPY → SURPRISED → HAPPY`. `CHARGING` overrides all states when `PIN_CHRG` is active-LOW.

Key loop flow:
1. Check charging pin (highest priority, can pre-empt any state).
2. Edge-detect touch (`justTouched = touched && !prevTouched`).
3. Evaluate state transitions (one switch/case, no nested logic).
4. Throttle render to `RENDER_INTERVAL`; only the render block calls `Face::draw*()`.

`setState()` resets `stateStart`, `inBlink`, `inLook`, `lookDx` — always use it instead of setting `state` directly.

### Face renderer (`src/face.h` / `src/face.cpp`)

`Face` wraps `Adafruit_SSD1306` and exposes one method per expression. Each method calls `clearDisplay()` + `display()` internally, so callers don't touch the display object directly.

Eye geometry is encoded as `static constexpr` members: `LX=18`, `RX=82`, `EW=28`, `EH=16`, `EY=8`. This yields symmetric 18 px margins and a 36 px centre gap on a 128 px canvas. Adjust these constants to reposition or resize the eyes.

Private primitives (`_normalEye`, `_happyEye`, `_sleepyEye`, `_surprisedEye`) draw a single eye and are composed by the public `draw*()` methods. `_happyEye` uses a filled parabola (`4·t·(1−t)·height`) to produce a `^` arch shape column-by-column.

### Adding a new expression

1. Add a private `_fooEye(int x, int y)` in `face.h` / `face.cpp`.
2. Add a public `drawFoo()` that calls `clearDisplay()`, both eye primitives, then `display()`.
3. Add a `FOO` value to the `State` enum in `main.cpp`.
4. Add transition logic in the state-machine switch and a `face.drawFoo()` call in the render switch.
