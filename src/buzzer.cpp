#include "buzzer.h"

// Duty cycle per volume level (8-bit resolution, 0–255).
// Lower duty = quieter; 128 = 50% = loudest for a passive buzzer.
static const uint8_t DUTIES[5] = { 0, 6, 20, 55, 128 };

static constexpr uint8_t RES = 8;   // LEDC resolution bits

Buzzer::Buzzer(uint8_t pin) : _pin(pin) {}

void Buzzer::begin() {
    ledcSetup(BUZZER_CHANNEL, 1000, RES);
    ledcAttachPin(_pin, BUZZER_CHANNEL);
    ledcWrite(BUZZER_CHANNEL, 0);
}

uint8_t Buzzer::_duty() const { return DUTIES[_vol]; }

void Buzzer::setVolume(uint8_t v) {
    _vol = constrain(v, 0, 4);
}

void Buzzer::cycleVolume() {
    _vol = (_vol >= 4) ? 0 : _vol + 1;
}

void Buzzer::_note(uint32_t freq, uint32_t ms) {
    if (_vol == 0) return;
    ledcSetup(BUZZER_CHANNEL, freq, RES);   // change frequency
    ledcWrite(BUZZER_CHANNEL, _duty());
    delay(ms);
    ledcWrite(BUZZER_CHANNEL, 0);
}

// ── Sound effects ─────────────────────────────────────

void Buzzer::playHappy() {
    _note(1000, 60);
    if (_vol) delay(20);
    _note(1300, 60);
    if (_vol) delay(20);
    _note(1700, 90);
}

void Buzzer::playWake() {
    _note(600, 55);
    if (_vol) delay(25);
    _note(900, 55);
    if (_vol) delay(25);
    _note(1200, 80);
}

void Buzzer::playSleep() {
    _note(900, 90);
    if (_vol) delay(20);
    _note(700, 110);
    if (_vol) delay(20);
    _note(500, 140);
}

void Buzzer::playSurprised() {
    _note(400, 40);
    if (_vol) delay(15);
    _note(800, 45);
    if (_vol) delay(15);
    _note(1300, 65);
}

void Buzzer::playVolumeBeep() {
    if (_vol == 0) return;
    _note(1000, 55);
}
