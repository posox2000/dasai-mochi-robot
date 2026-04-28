#include "face.h"

// ── private eye primitives ────────────────────────────

void Face::_normalEye(int x, int y, int8_t dx) {
    _d.fillRoundRect(x, y, EW, EH, ER, SSD1306_WHITE);
    // Pupil clamped inside the white area
    int px = constrain(x + EW / 2 + dx, x + 4, x + EW - 5);
    int py = y + EH / 2;
    _d.fillCircle(px, py, 4, SSD1306_BLACK);
    // Glint — gives life
    _d.drawPixel(px - 1, py - 2, SSD1306_WHITE);
}

// Happy: full eye + cheek-push mask (DeskBuddy style)
// Black rect erases the lower strip; large black circle below the eye
// creates a curved lower boundary — like round cheeks pushing up.
void Face::_happyEye(int x, int y) {
    _d.fillRoundRect(x, y, EW, EH, ER, SSD1306_WHITE);
    int px = x + EW / 2, py = y + EH / 2;
    _d.fillCircle(px, py, 4, SSD1306_BLACK);
    _d.drawPixel(px - 1, py - 2, SSD1306_WHITE);
    // Cheek-push mask: erase bottom ~40% + curved circle boundary
    _d.fillRect(x, y + EH - 6, EW, 8, SSD1306_BLACK);
    _d.fillCircle(px, y + EH + 5, EW / 2 + 3, SSD1306_BLACK);
}

// Sleepy: full eye + heavy upper-lid mask (DeskBuddy style)
// Black rect from top erases top half+2 → pupil peeks out at bottom.
void Face::_sleepyEye(int x, int y) {
    _d.fillRoundRect(x, y, EW, EH, ER, SSD1306_WHITE);
    _d.fillRect(x, y, EW, EH / 2 + 2, SSD1306_BLACK);
}

// Full circle with tiny pupil and glint
void Face::_surprisedEye(int x, int y) {
    int cx = x + EW / 2;
    int cy = y + EH / 2;
    _d.fillCircle(cx, cy, EH / 2, SSD1306_WHITE);
    _d.fillCircle(cx, cy, 2, SSD1306_BLACK);
    _d.drawPixel(cx - 1, cy - 2, SSD1306_WHITE);
}

// ── public API ────────────────────────────────────────

void Face::drawNormal(bool blink, int8_t lookDx) {
    _d.clearDisplay();
    if (blink) {
        int my = EY + EH / 2;
        _d.drawLine(LX + 3, my,     LX + EW - 4, my,     SSD1306_WHITE);
        _d.drawLine(LX + 3, my + 1, LX + EW - 4, my + 1, SSD1306_WHITE);
        _d.drawLine(RX + 3, my,     RX + EW - 4, my,     SSD1306_WHITE);
        _d.drawLine(RX + 3, my + 1, RX + EW - 4, my + 1, SSD1306_WHITE);
    } else {
        _normalEye(LX, EY, lookDx);
        _normalEye(RX, EY, lookDx);
    }
    _d.display();
}

void Face::drawHappy() {
    _d.clearDisplay();
    _happyEye(LX, EY);
    _happyEye(RX, EY);
    // Blush — three dots beside each eye, kept within display bounds
    int by = EY + EH - 3;   // inside lower portion of eye area
    _d.drawPixel(LX - 5, by,     SSD1306_WHITE);
    _d.drawPixel(LX - 4, by + 1, SSD1306_WHITE);
    _d.drawPixel(LX - 3, by,     SSD1306_WHITE);
    _d.drawPixel(RX + EW + 2, by,     SSD1306_WHITE);
    _d.drawPixel(RX + EW + 3, by + 1, SSD1306_WHITE);
    _d.drawPixel(RX + EW + 4, by,     SSD1306_WHITE);
    _d.display();
}

void Face::drawSleepy() {
    _d.clearDisplay();
    _sleepyEye(LX, EY);
    _sleepyEye(RX, EY);
    // zzz in right margin (x>RX+EW=110), below the yellow band
    _d.setTextSize(1);
    _d.setTextColor(SSD1306_WHITE);
    _d.setCursor(112, 11); _d.print("z");
    _d.setCursor(118, 18); _d.print("z");
    _d.setCursor(112, 24); _d.print("z");
    _d.display();
}

void Face::drawSurprised() {
    _d.clearDisplay();
    _surprisedEye(LX, EY);
    _surprisedEye(RX, EY);
    _d.display();
}

void Face::overlayVolumeBar(uint8_t level) {
    // 4 bars of increasing height drawn in the yellow strip (y=0–7).
    // Bars to the left of both eyes; all bars outlined, filled up to 'level'.
    static const int8_t BX[] = { 4, 12, 20, 28 };
    static const int8_t BH[] = { 2,  4,  6,  7 };
    for (uint8_t i = 0; i < 4; i++) {
        int by = 7 - BH[i];
        if (i < level)
            _d.fillRect(BX[i], by, 5, BH[i], SSD1306_WHITE);
        else
            _d.drawRect(BX[i], by, 5, BH[i], SSD1306_WHITE);
    }
    _d.display();
}

void Face::drawCharging() {
    _d.clearDisplay();
    _d.setTextSize(1);
    _d.setTextColor(SSD1306_WHITE);
    // Centred "CHG" label
    _d.setCursor(55, 2);
    _d.print("CHG");
    // Battery outline + terminal
    _d.drawRect(44, 14, 38, 14, SSD1306_WHITE);
    _d.fillRect(82, 18,  4,  6, SSD1306_WHITE);
    // Animated fill: pulses 0→full over 2 s
    int fillW = (int)(((millis() % 2000) / 2000.0f) * 34);
    if (fillW > 0) _d.fillRect(46, 16, fillW, 10, SSD1306_WHITE);
    _d.display();
}
