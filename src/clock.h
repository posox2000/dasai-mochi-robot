#pragma once
#include <Arduino.h>

// Manages WiFi connection (via WiFiManager captive portal),
// NTP time sync, and timezone persistence (Preferences / NVS).
class ClockManager {
public:
    // Call once in setup(). forcePortal=true always opens the config AP.
    void begin(int8_t defaultTz, uint8_t defaultWakeMin, bool forcePortal = false);

    // Call in loop() — triggers hourly NTP re-sync without blocking.
    void update();

    bool          synced()        const { return _synced; }
    bool          wifiConnected() const;
    unsigned long wakeMs()        const { return (unsigned long)_wakeMin * 60000UL; }

    // Fills out with "HH:MM\0". Returns "--:--" if not synced.
    void timeStr(char out[6]) const;

    // Fills out with "MMM D\0". Returns "---" if not synced.
    void dateStr(char out[12]) const;

private:
    bool          _synced   = false;
    int8_t        _tz       = 0;
    uint8_t       _wakeMin  = 5;
    unsigned long _lastSync = 0;

    void _syncNTP();
};
