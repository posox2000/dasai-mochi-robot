#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Fonts/Org_01.h>
#include "config.h"
#include "face.h"
#include "buzzer.h"
#include "clock.h"

// ── Globals ───────────────────────────────────────────

Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Face         face(oled);
Buzzer       buzzer(PIN_BUZZER);
ClockManager clk;

enum State : uint8_t { IDLE, HAPPY, SLEEPY, SURPRISED, CHARGING };

State         state      = IDLE;
unsigned long stateStart = 0;
unsigned long lastTouch  = 0;

unsigned long nextBlink  = 0;
unsigned long blinkStart = 0;
bool          inBlink    = false;

unsigned long nextLook = 0;
unsigned long lookEnd  = 0;
bool          inLook   = false;
int8_t        lookDx   = 0;

unsigned long lastRender     = 0;
bool          prevTouched    = false;
unsigned long touchStart     = 0;
unsigned long volumeHintEnd  = 0;
unsigned long lastShortPress = 0;
unsigned long statusHintEnd  = 0;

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
        for (;;) delay(500);
    }
    oled.clearDisplay();
    oled.display();

    buzzer.begin();

    pinMode(PIN_TOUCH, INPUT);
    if (PIN_CHRG  != -1) pinMode(PIN_CHRG,  INPUT_PULLUP);
    if (PIN_STDBY != -1) pinMode(PIN_STDBY, INPUT_PULLUP);

    // Show boot prompt and wait 2 s for TTP223 to stabilise + user to hold
    oled.setFont(&Org_01);
    oled.setTextColor(SSD1306_WHITE);
    oled.clearDisplay();
    oled.setCursor(2, 14); oled.print("Hold touch = WiFi setup");
    oled.setCursor(2, 22); oled.print("Release   = connect");
    oled.setCursor(2, 30); oled.print("(2 sec...)");
    oled.display();
    delay(2000);
    oled.setFont(nullptr);  // restore default font

    bool forcePortal = (digitalRead(PIN_TOUCH) == HIGH);
    oled.clearDisplay();
    if (forcePortal) {
        oled.setCursor(22, 0);  oled.print("[ WiFi Setup ]");
        oled.setCursor(0,  9);  oled.print("1. Join WiFi:");
        oled.setCursor(0, 17);  oled.print(WIFI_AP_NAME);
        oled.setCursor(0, 25);  oled.print("2. Go 192.168.4.1");
    } else {
        oled.setCursor(28, 12); oled.print("Connecting...");
    }
    oled.display();

    clk.begin(DEFAULT_TZ_OFFSET, DEFAULT_WAKE_MIN, forcePortal);

    randomSeed(esp_random());

    unsigned long now = millis();
    lastTouch = now;
    nextBlink = now + random(BLINK_MIN,         BLINK_MAX);
    nextLook  = now + random(LOOK_INTERVAL_MIN, LOOK_INTERVAL_MAX);
}

// ── Main loop ─────────────────────────────────────────

void loop() {
    unsigned long now = millis();

    clk.update();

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
        char tStr[6]; clk.timeStr(tStr);
        face.overlayStatusBar(clk.synced() ? tStr : nullptr, nullptr, -1);
        face.flush();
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

    // ── Double-tap: show status hint ──────────────────
    bool doubleTap = false;
    if (shortPress) {
        if (lastShortPress > 0 && now - lastShortPress < DOUBLE_TAP_MS) {
            doubleTap    = true;
            lastShortPress = 0;
        } else {
            lastShortPress = now;
        }
    }
    if (doubleTap) statusHintEnd = now + 2000;

    // ── Long press: cycle volume ───────────────────────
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
            if (shortPress || now - stateStart >= clk.wakeMs()) {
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

    // Draw face into framebuffer
    switch (state) {
        case IDLE: {
            if (!inBlink && now >= nextBlink) {
                inBlink    = true;
                blinkStart = now;
            }
            if (inBlink && now - blinkStart >= BLINK_DURATION) {
                inBlink   = false;
                nextBlink = now + random(BLINK_MIN, BLINK_MAX);
            }
            if (!inLook && now >= nextLook) {
                inLook  = true;
                lookDx  = (int8_t)((random(3) - 1) * 5);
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

    // Overlay yellow strip
    bool showStatus = (now < statusHintEnd);
    bool showClock  = !showStatus && (state == SLEEPY && clk.synced());
    char tStr[6]  = {};
    char dStr[12] = {};
    if (showStatus) {
        snprintf(tStr, sizeof(tStr), clk.wifiConnected() ? "WIFI" : "NO-WIFI");
        face.overlayStatusBar(tStr, nullptr, (int8_t)buzzer.volume());
    } else {
        if (showClock) { clk.timeStr(tStr); clk.dateStr(dStr); }
        face.overlayStatusBar(
            showClock ? tStr : nullptr,
            showClock ? dStr : nullptr,
            (now < volumeHintEnd) ? (int8_t)buzzer.volume() : (int8_t)-1
        );
    }

    // Single I2C flush per frame
    face.flush();
}
