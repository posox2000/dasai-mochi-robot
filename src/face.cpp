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

// Crescent: full circle, top half erased → U-shaped bottom arc
void Face::_happyEye(int x, int y) {
    int cx = x + EW / 2;
    int cy = y + EH / 2;
    _d.fillCircle(cx, cy, EW / 2, SSD1306_WHITE);
    // Erase top half, leaving the bottom crescent
    _d.fillRect(x - 1, y - 1, EW + 2, EH / 2 + 1, SSD1306_BLACK);
}

// Full droop: normal eye with bottom 2/3 erased → barely-open lid
void Face::_sleepyEye(int x, int y) {
    _d.fillRoundRect(x, y, EW, EH, ER, SSD1306_WHITE);
    // Erase bottom 2/3
    _d.fillRect(x, y + EH / 3, EW, EH - EH / 3, SSD1306_BLACK);
    // Lower lid line
    _d.drawLine(x + 2, y + EH / 3, x + EW - 3, y + EH / 3, SSD1306_WHITE);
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
    // Blush — three dots beside each eye
    int by = EY + EH + 3;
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
    // Static zzz in top-right corner
    _d.setTextSize(1);
    _d.setTextColor(SSD1306_WHITE);
    _d.setCursor(108,  2); _d.print("z");
    _d.setCursor(114, 10); _d.print("z");
    _d.setCursor(120,  2); _d.print("z");
    _d.display();
}

void Face::drawSurprised() {
    _d.clearDisplay();
    _surprisedEye(LX, EY);
    _surprisedEye(RX, EY);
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
