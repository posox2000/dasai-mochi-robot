#pragma once
#include <Adafruit_SSD1306.h>

// Draws robot face expressions on a 128×32 SSD1306 display.
// All draw*() methods write to the framebuffer only.
// Call flush() once after all drawing to push to the display.
class Face {
public:
    explicit Face(Adafruit_SSD1306& d) : _d(d) {}

    // blink=true draws closed-eye lines; lookDx shifts pupils left/right
    void drawNormal(bool blink, int8_t lookDx);
    void drawHappy();
    void drawSleepy();
    void drawSurprised();
    void drawCharging();

    // Yellow strip overlay (y=0–7): "HH:MM  dd-Mmm-yyyy" on left, volume bars on right.
    // Pass nullptr / -1 to skip any element. Call before flush().
    void overlayStatusBar(const char* timeStr, const char* dateStr, int8_t volLevel);

    // Sends the framebuffer to the display via I2C. Call once per frame.
    void flush();

private:
    Adafruit_SSD1306& _d;

    // ── eye geometry ─────────────────────────────────
    // 128 px wide: 18px margin | 28px eye | 36px gap | 28px eye | 18px margin
    // Yellow band occupies top ~8 px on common 128×32 two-colour OLEDs.
    // Eyes start at EY=10 (2 px below yellow) and extend to y=30 (EY+EH).
    static constexpr int EW = 28, EH = 20, ER = 4;
    static constexpr int EY = 10;  // top edge of both eyes
    static constexpr int LX = 18;  // left eye left edge
    static constexpr int RX = 82;  // right eye left edge

    void _normalEye(int x, int y, int8_t dx);
    void _happyEye(int x, int y);
    void _sleepyEye(int x, int y);
    void _surprisedEye(int x, int y);
};
