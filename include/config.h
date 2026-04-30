#pragma once

// ── I2C (ESP32-S2 Mini) ───────────────────────────────
#define PIN_SDA  33
#define PIN_SCL  35

// ── TTP223 capacitive touch — active HIGH ─────────────
#define PIN_TOUCH     12
#define LONG_PRESS_MS  2000UL  // hold ≥ 2 s to cycle volume
#define DOUBLE_TAP_MS   400UL  // gap between taps for double-tap

// ── Buzzer (passive, driven via LEDC PWM) ─────────────
// YMD-12095 is rated 5 V; direct 3.3 V GPIO drive works at lower volume.
// For full volume use an NPN transistor (e.g. 2N2222) between GPIO and buzzer.
#define PIN_BUZZER      16
#define BUZZER_CHANNEL   0     // LEDC channel (0–7 available)
#define DEFAULT_VOLUME   1     // 0=mute … 4=max

// ── TP4056 charge-status LEDs — active LOW ────────────
// CAUTION: these LED pins can float to VBAT (~4.2 V) when
// inactive — use a 10 kΩ pull-down or level-shifter before
// connecting to 3.3 V GPIO. Set to -1 to disable.
#define PIN_CHRG  -1
#define PIN_STDBY -1

// ── WiFi / NTP ────────────────────────────────────────
// Hold touch at power-on to force the config portal.
#define WIFI_AP_NAME      "DasaiMochi-Config"  // open AP, no password
#define NTP_SERVER        "pool.ntp.org"
#define NTP_SYNC_MS       3600000UL             // re-sync every hour
#define DEFAULT_TZ_OFFSET 0                     // UTC offset in hours

// ── SSD1306 0.92" OLED (128×32) ───────────────────────
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT  32
#define OLED_RESET     -1
#define OLED_ADDR    0x3C

// ── Timing (ms) ───────────────────────────────────────
#define SLEEPY_TIMEOUT       30000UL   // idle → sleepy
#define HAPPY_DURATION        3000UL   // happy → idle
#define SURPRISED_DURATION     800UL   // surprised → happy
#define BLINK_MIN             3000UL
#define BLINK_MAX             8000UL
#define BLINK_DURATION         150UL
#define LOOK_INTERVAL_MIN     8000UL
#define LOOK_INTERVAL_MAX    20000UL
#define LOOK_DURATION         1000UL
#define DEFAULT_WAKE_MIN         5     // sleepy → surprised auto-wake interval (minutes)
#define RENDER_INTERVAL         50UL   // ~20 fps
