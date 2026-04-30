#include "face.h"

// ── private eye primitives ────────────────────────────

void Face::_normalEye(int x, int y, int8_t dx) {
    _d.fillRoundRect(x, y, EW, EH, ER, SSD1306_WHITE);
    int px = constrain(x + EW / 2 + dx, x + 4, x + EW - 5);
    int py = y + EH / 2;
    _d.fillCircle(px, py, 4, SSD1306_BLACK);
    _d.drawPixel(px - 1, py - 2, SSD1306_WHITE);  // glint
}

// Happy: full eye + cheek-push mask (DeskBuddy style)
void Face::_happyEye(int x, int y) {
    _d.fillRoundRect(x, y, EW, EH, ER, SSD1306_WHITE);
    int px = x + EW / 2, py = y + EH / 2;
    _d.fillCircle(px, py, 4, SSD1306_BLACK);
    _d.drawPixel(px - 1, py - 2, SSD1306_WHITE);
    _d.fillRect(x, y + EH - 6, EW, 8, SSD1306_BLACK);
    _d.fillCircle(px, y + EH + 5, EW / 2 + 3, SSD1306_BLACK);
}

// Sleepy: full eye + heavy upper-lid mask (DeskBuddy style)
void Face::_sleepyEye(int x, int y) {
    _d.fillRoundRect(x, y, EW, EH, ER, SSD1306_WHITE);
    _d.fillRect(x, y, EW, EH / 2 + 2, SSD1306_BLACK);
}

// Full circle with tiny pupil and glint
void Face::_surprisedEye(int x, int y) {
    int cx = x + EW / 2, cy = y + EH / 2;
    _d.fillCircle(cx, cy, EH / 2, SSD1306_WHITE);
    _d.fillCircle(cx, cy, 2, SSD1306_BLACK);
    _d.drawPixel(cx - 1, cy - 2, SSD1306_WHITE);
}

// ── public draw API (writes to framebuffer, no display()) ─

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
}

void Face::drawHappy() {
    _d.clearDisplay();
    _happyEye(LX, EY);
    _happyEye(RX, EY);
    int by = EY + EH - 3;
    _d.drawPixel(LX - 5, by,     SSD1306_WHITE);
    _d.drawPixel(LX - 4, by + 1, SSD1306_WHITE);
    _d.drawPixel(LX - 3, by,     SSD1306_WHITE);
    _d.drawPixel(RX + EW + 2, by,     SSD1306_WHITE);
    _d.drawPixel(RX + EW + 3, by + 1, SSD1306_WHITE);
    _d.drawPixel(RX + EW + 4, by,     SSD1306_WHITE);
}

void Face::drawSleepy() {
    _d.clearDisplay();
    _sleepyEye(LX, EY);
    _sleepyEye(RX, EY);

    // Two z's floating upward in right margin, staggered by half a cycle
    static constexpr uint16_t PERIOD = 2400;
    unsigned long t = millis();
    _d.setTextSize(1);
    _d.setTextColor(SSD1306_WHITE);
    for (uint8_t i = 0; i < 2; i++) {
        float p  = (float)((t + i * (PERIOD / 2)) % PERIOD) / PERIOD;
        int   zy = 26 - (int)(p * 34);
        int   zx = 112 + (int)(p * 4);
        if (zy >= 8 && zy < 28) {
            _d.setCursor(zx, zy);
            _d.print("z");
        }
    }
}

void Face::drawSurprised() {
    _d.clearDisplay();
    _surprisedEye(LX, EY);
    _surprisedEye(RX, EY);
}

void Face::drawCharging() {
    _d.clearDisplay();
    _d.setTextSize(1);
    _d.setTextColor(SSD1306_WHITE);
    _d.setCursor(55, 2);
    _d.print("CHG");
    _d.drawRect(44, 14, 38, 14, SSD1306_WHITE);
    _d.fillRect(82, 18, 4, 6, SSD1306_WHITE);
    int fillW = (int)(((millis() % 2000) / 2000.0f) * 34);
    if (fillW > 0) _d.fillRect(46, 16, fillW, 10, SSD1306_WHITE);
}

// ── Yellow-strip overlay ──────────────────────────────

void Face::overlayStatusBar(const char* timeStr, const char* dateStr, int8_t volLevel) {
    // Time + date in yellow strip — default 5×7 font fills the 8 px strip exactly
    if (timeStr) {
        _d.setTextSize(1);
        _d.setTextColor(SSD1306_WHITE);

        // Time: left edge
        _d.setCursor(0, 0);
        _d.print(timeStr);

        // Date: right edge (measure first to align)
        if (dateStr) {
            int16_t x1, y1;
            uint16_t w, h;
            _d.getTextBounds(dateStr, 0, 0, &x1, &y1, &w, &h);
            _d.setCursor(128 - (int16_t)w, 0);
            _d.print(dateStr);
        }
    }
    // Volume bars on the right (x=90–119), 4 bars of increasing height
    if (volLevel >= 0) {
        static const int8_t BX[] = { 90, 98, 106, 114 };
        static const int8_t BH[] = {  2,  4,   6,   7 };
        for (uint8_t i = 0; i < 4; i++) {
            int by = 7 - BH[i];
            if (i < (uint8_t)volLevel)
                _d.fillRect(BX[i], by, 5, BH[i], SSD1306_WHITE);
            else
                _d.drawRect(BX[i], by, 5, BH[i], SSD1306_WHITE);
        }
    }
}

// ── Single I2C flush ──────────────────────────────────

void Face::flush() {
    _d.display();
}
