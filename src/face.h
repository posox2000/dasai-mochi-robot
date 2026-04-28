#pragma once
#include <Adafruit_SSD1306.h>

// Draws robot face expressions on a 128×32 SSD1306 display.
// Twin 28×16 rounded-rect eyes, vertically centred.
class Face {
public:
    explicit Face(Adafruit_SSD1306& d) : _d(d) {}

    // blink=true draws closed-eye lines; lookDx shifts pupils left/right
    void drawNormal(bool blink, int8_t lookDx);

    void drawHappy();      // ^ arch eyes with blush dots
    void drawSleepy();     // half-closed eyes + zzz
    void drawSurprised();  // wide-open O_O eyes
    void drawCharging();   // battery fill animation

private:
    Adafruit_SSD1306& _d;

    // ── eye geometry ─────────────────────────────────
    // 128 px wide: 18px margin | 28px eye | 36px gap | 28px eye | 18px margin
    static constexpr int EW = 28, EH = 16, ER = 4;
    static constexpr int EY = 8;   // top edge of both eyes (display centred)
    static constexpr int LX = 18;  // left eye left edge
    static constexpr int RX = 82;  // right eye left edge

    void _normalEye(int x, int y, int8_t dx);
    void _happyEye(int x, int y);
    void _sleepyEye(int x, int y);
    void _surprisedEye(int x, int y);
};
