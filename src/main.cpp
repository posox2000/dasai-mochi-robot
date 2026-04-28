#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"
#include "face.h"
#include "buzzer.h"

// ── Globals ───────────────────────────────────────────

Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Face   face(oled);
Buzzer buzzer(PIN_BUZZER);

enum State : uint8_t { IDLE, HAPPY, SLEEPY, SURPRISED, CHARGING };

State         state      = IDLE;
unsigned long stateStart = 0;
unsigned long lastTouch  = 0;

// Blink scheduler
unsigned long nextBlink  = 0;
unsigned long blinkStart = 0;
bool          inBlink    = false;

// Look-around scheduler
unsigned long nextLook = 0;
unsigned long lookEnd  = 0;
bool          inLook   = false;
int8_t        lookDx   = 0;

// Render throttle
unsigned long lastRender = 0;

// Touch tracking (release-edge for long/short press detection)
bool          prevTouched    = false;
unsigned long touchStart     = 0;
unsigned long volumeHintEnd  = 0;   // show volume bar until this timestamp

// ── Helpers ───────────────────────────────────────────

static inline bool chargeActive(int pin) {
    return (pin != -1) && (digitalRead(pin) == LOW);
}

static void setState(State s) {
    state      = s;
    stateStart = millis();
    inBlink    = false;
    inLook     = false;
    lookDx     = 0;
}

// ── Setup ─────────────────────────────────────────────

void setup() {
    Wire.begin(PIN_SDA, PIN_SCL);

    if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
        for (;;) delay(500);   // halt — check wiring
    }
    oled.clearDisplay();
    oled.display();

    buzzer.begin();

    pinMode(PIN_TOUCH, INPUT);
    if (PIN_CHRG  != -1) pinMode(PIN_CHRG,  INPUT_PULLUP);
    if (PIN_STDBY != -1) pinMode(PIN_STDBY, INPUT_PULLUP);

    randomSeed(esp_random());

    unsigned long now = millis();
    lastTouch = now;
    nextBlink = now + random(BLINK_MIN,         BLINK_MAX);
    nextLook  = now + random(LOOK_INTERVAL_MIN, LOOK_INTERVAL_MAX);
}

// ── Main loop ─────────────────────────────────────────

void loop() {
    unsigned long now = millis();

    // ── Charging detection (overrides all states) ─────
    bool charging = chargeActive(PIN_CHRG);
    if (charging && state != CHARGING) {
        setState(CHARGING);
    } else if (!charging && state == CHARGING) {
        lastTouch = now;
        setState(IDLE);
    }

    if (state == CHARGING) {
        face.drawCharging();
        delay(100);
        return;
    }

    // ── Touch: release-edge detection ─────────────────
    bool touched      = (digitalRead(PIN_TOUCH) == HIGH);
    bool justPressed  = touched && !prevTouched;
    bool justReleased = !touched && prevTouched;
    prevTouched       = touched;

    if (justPressed) touchStart = now;
    if (touched)     lastTouch  = now;

    bool longPress  = justReleased && (now - touchStart >= LONG_PRESS_MS);
    bool shortPress = justReleased && (now - touchStart <  LONG_PRESS_MS);

    // ── Long press: cycle volume (works in any state) ─
    if (longPress) {
        buzzer.cycleVolume();
        buzzer.playVolumeBeep();
        volumeHintEnd = now + 2000;
    }

    // ── State transitions ─────────────────────────────
    switch (state) {
        case IDLE:
            if (shortPress) {
                buzzer.playHappy();
                setState(HAPPY);
            } else if (now - lastTouch > SLEEPY_TIMEOUT) {
                buzzer.playSleep();
                setState(SLEEPY);
            }
            break;

        case HAPPY:
            if (now - stateStart > HAPPY_DURATION)
                setState(IDLE);
            break;

        case SLEEPY:
            if (shortPress || now - stateStart >= AUTO_WAKE_INTERVAL) {
                lastTouch = now;
                buzzer.playWake();
                setState(SURPRISED);
            }
            break;

        case SURPRISED:
            if (now - stateStart > SURPRISED_DURATION)
                setState(HAPPY);
            break;

        default: break;
    }

    // ── Render at fixed 20 fps ────────────────────────
    if (now - lastRender < RENDER_INTERVAL) return;
    lastRender = now;

    switch (state) {
        case IDLE: {
            // Blink
            if (!inBlink && now >= nextBlink) {
                inBlink    = true;
                blinkStart = now;
            }
            if (inBlink && now - blinkStart >= BLINK_DURATION) {
                inBlink   = false;
                nextBlink = now + random(BLINK_MIN, BLINK_MAX);
            }
            // Look-around
            if (!inLook && now >= nextLook) {
                inLook  = true;
                lookDx  = (int8_t)((random(3) - 1) * 5);  // -5, 0, or +5
                lookEnd = now + LOOK_DURATION;
            }
            if (inLook && now >= lookEnd) {
                inLook   = false;
                lookDx   = 0;
                nextLook = now + random(LOOK_INTERVAL_MIN, LOOK_INTERVAL_MAX);
            }
            face.drawNormal(inBlink, lookDx);
            break;
        }
        case HAPPY:     face.drawHappy();     break;
        case SLEEPY:    face.drawSleepy();    break;
        case SURPRISED: face.drawSurprised(); break;
        default:        break;
    }

    // Volume bar overlay — drawn on top of current face for 2 s after change
    if (now < volumeHintEnd)
        face.overlayVolumeBar(buzzer.volume());
}
