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
| Buzzer+ | GPIO 16 | LEDC PWM, passive buzzer |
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

                           YMD-12095 Buzzer (passive, 5 V)
                           ────────────────────────────────
GPIO 16 ────────────────── + (direct 3.3 V works, lower volume)
GND  ──────────────────── −
For full volume: add NPN transistor (e.g. 2N2222):
  GPIO 16 → 1 kΩ → Base; Collector → Buzzer+; Emitter → GND; 5V → Buzzer−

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

## WiFi & Clock Setup

On first boot (or holding touch at power-on) the robot opens a WiFi AP named **`DasaiMochi-Config`** (no password). Connect with any device and a captive portal opens automatically — enter your SSID, password, and UTC offset. Settings are saved to NVS and survive reboots.

Time (`HH:MM`) is displayed in the yellow strip once NTP syncs. The clock re-syncs every hour silently in the background (`NTP_SYNC_MS`). If WiFi is unavailable the robot runs normally without the clock.

## Architecture

All configuration (pins, I2C address, timing constants, AP name, NTP server) lives in `include/config.h`. Change hardware layout there only.

### State machine (`src/main.cpp`)

`loop()` runs a single flat state machine at ~20 fps (`RENDER_INTERVAL 50 ms`). States: `IDLE → HAPPY → IDLE`, `IDLE → SLEEPY → SURPRISED → HAPPY`. `CHARGING` overrides all states when `PIN_CHRG` is active-LOW. `SLEEPY` also auto-wakes via `AUTO_WAKE_INTERVAL` (5 min) using `stateStart`.

Key loop flow:
1. `clk.update()` — hourly NTP re-sync (non-blocking after first sync).
2. Check charging pin (highest priority).
3. Detect touch release-edge: `duration < LONG_PRESS_MS` = short press; `≥ LONG_PRESS_MS` = long press.
4. Long press cycles buzzer volume and shows a 2 s volume hint in the yellow strip.
5. State transitions use short press only.
6. Throttle render to `RENDER_INTERVAL`; draw face → call `overlayStatusBar()` → call `flush()` once per frame.

`setState()` resets `stateStart`, `inBlink`, `inLook`, `lookDx` — always use it instead of setting `state` directly.

### Face renderer (`src/face.h` / `src/face.cpp`)

`Face` wraps `Adafruit_SSD1306`. All `draw*()` methods write to the framebuffer only — no `display()` call. Call `face.flush()` once after all drawing to send one I2C transfer per frame.

Eye geometry (`static constexpr`): `LX=18`, `RX=82`, `EW=28`, `EH=20`, `EY=10`. Eyes span y=10–30, sitting below the yellow band. Adjust these constants to reposition or resize eyes.

Eye styles use a **draw-then-mask** approach (DeskBuddy-inspired): draw the full rounded-rect eye with pupil, then apply black rects/circles on top. `_happyEye` uses a cheek-push circle mask; `_sleepyEye` erases the top half with a rect.

`overlayStatusBar(timeStr, volLevel)` draws into the yellow strip (y=0–7): clock `HH:MM` at x=2 (left) and 4 graduated volume bars at x=90–119 (right). Pass `nullptr` / `-1` to skip either element. Call before `flush()`.

### Buzzer (`src/buzzer.h` / `src/buzzer.cpp`)

`Buzzer` drives a passive buzzer via ESP32 LEDC PWM on `PIN_BUZZER`. Volume levels 0–4 map to duty cycles `{0, 6, 20, 55, 128}` (8-bit). All sound effects are short blocking calls (≤ 300 ms). `cycleVolume()` advances 0→1→2→3→4→0.

| Method | Trigger | Tones (freq Hz / duration ms) |
|--------|---------|-------------------------------|
| `playHappy()` | Short tap in IDLE | 1000/60 → 1300/60 → 1700/90 (ascending chirp) |
| `playWake()` | Touch or auto-wake from SLEEPY | 600/55 → 900/55 → 1200/80 (soft ascending) |
| `playSleep()` | IDLE → SLEEPY timeout | 900/90 → 700/110 → 500/140 (descending drowsy) |
| `playSurprised()` | SLEEPY → SURPRISED | 400/40 → 800/45 → 1300/65 (low-high stab) |
| `playVolumeBeep()` | Long-press volume cycle | 1000/55 (single confirm tone) |

To add a new sound: add a `playFoo()` method that chains `_note(freq, ms)` calls with `delay()` gaps. Keep total duration under ~300 ms to avoid stalling the render loop.

### Clock (`src/clock.h` / `src/clock.cpp`)

`ClockManager::begin(defaultTz, forcePortal)` blocks while WiFiManager runs (auto-connect or captive portal). After WiFi connects it calls `configTime()` and waits up to 5 s for the first NTP sync. Timezone (hours, `-12..+14`) is stored in NVS namespace `"mochi"` key `"tz"` via `Preferences`. `update()` re-syncs every `NTP_SYNC_MS` without blocking (skips the wait loop on subsequent syncs). `timeStr(char[6])` returns `"HH:MM"` or `"--:--"`.

### Adding a new expression

1. Add a private `_fooEye(int x, int y)` in `face.h` / `face.cpp`.
2. Add a public `drawFoo()` that calls `clearDisplay()` + both eye primitives (no `display()` call).
3. Add a `FOO` value to the `State` enum in `main.cpp`.
4. Add transition logic in the state-machine switch, a sound call on `buzzer`, and a `face.drawFoo()` call in the render switch (before `overlayStatusBar` + `flush()`).
