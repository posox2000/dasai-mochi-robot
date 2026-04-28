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

    // Draws 4 graduated volume bars in the yellow strip (y=0–7).
    // Call after draw*() to overlay without clearing the face.
    // level: 0=mute, 1–4 filled bars.
    void overlayVolumeBar(uint8_t level);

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
