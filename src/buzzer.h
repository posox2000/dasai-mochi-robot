#pragma once
#include <Arduino.h>
#include "config.h"

// Passive buzzer driver using ESP32 LEDC PWM.
// Volume is controlled by PWM duty cycle (0 = silent, 4 = 50% duty / max).
// Long-press the touch sensor to cycle through levels: mute→low→med→high→max→mute.
class Buzzer {
public:
    explicit Buzzer(uint8_t pin);
    void    begin();

    uint8_t volume() const { return _vol; }
    void    setVolume(uint8_t v);   // 0 = mute … 4 = max
    void    cycleVolume();          // advances and wraps

    // Sound effects — all blocking, durations ≤ 300 ms total
    void    playHappy();
    void    playWake();
    void    playSleep();
    void    playSurprised();
    void    playVolumeBeep();       // short confirm tone at current volume

private:
    uint8_t _pin;
    uint8_t _vol = DEFAULT_VOLUME;

    void    _note(uint32_t freq, uint32_t ms);
    uint8_t _duty() const;
};
