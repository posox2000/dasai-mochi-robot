#include "clock.h"
#include "config.h"
#include <WiFi.h>
#include <WiFiManager.h>
#include <Preferences.h>
#include <time.h>

static const char PREF_NS[]   = "mochi";
static const char PREF_TZ[]   = "tz";
static const char PREF_WAKE[] = "wake";

void ClockManager::begin(int8_t defaultTz, uint8_t defaultWakeMin, bool forcePortal) {
    Preferences prefs;
    prefs.begin(PREF_NS, true);
    _tz      = (int8_t) prefs.getInt(PREF_TZ,   defaultTz);
    _wakeMin = (uint8_t)prefs.getInt(PREF_WAKE, defaultWakeMin);
    prefs.end();

    bool connected = false;

    if (forcePortal) {
        // Full captive-portal flow — blocks until user configures or 3 min timeout
        char tzBuf[5], wakeBuf[4];
        snprintf(tzBuf,   sizeof(tzBuf),   "%d", _tz);
        snprintf(wakeBuf, sizeof(wakeBuf), "%d", _wakeMin);
        WiFiManagerParameter tzParam  ("tz",   "UTC offset (-12..+14)",   tzBuf,   4);
        WiFiManagerParameter wakeParam("wake", "Auto-wake delay (min 1..60)", wakeBuf, 3);

        WiFiManager wm;
        wm.setConfigPortalTimeout(180);
        wm.setBreakAfterConfig(true);
        wm.addParameter(&tzParam);
        wm.addParameter(&wakeParam);
        connected = wm.startConfigPortal(WIFI_AP_NAME);

        // Save both params regardless of connection result
        int8_t  newTz   = (int8_t) constrain(atoi(tzParam.getValue()),   -12, 14);
        uint8_t newWake = (uint8_t)constrain(atoi(wakeParam.getValue()),    1, 60);
        if (newTz != _tz || newWake != _wakeMin) {
            _tz      = newTz;
            _wakeMin = newWake;
            Preferences prefs2;
            prefs2.begin(PREF_NS, false);
            prefs2.putInt(PREF_TZ,   _tz);
            prefs2.putInt(PREF_WAKE, _wakeMin);
            prefs2.end();
        }

        if (!connected) {
            delay(500);
            ESP.restart();
        }
    } else {
        // Quick attempt using stored credentials — max 8 s, no portal on failure
        WiFi.begin();
        unsigned long t = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - t < 8000) {
            delay(250);
        }
        connected = (WiFi.status() == WL_CONNECTED);
    }

    if (connected) _syncNTP();
}

bool ClockManager::wifiConnected() const {
    return WiFi.status() == WL_CONNECTED;
}

void ClockManager::_syncNTP() {
    configTime((long)_tz * 3600L, 0, NTP_SERVER);
    if (!_synced) {
        time_t t = 0;
        for (int i = 0; i < 50 && t < 1000000000L; i++) {
            delay(100);
            time(&t);
        }
        _synced = (t > 1000000000L);
    }
    _lastSync = millis();
}

void ClockManager::update() {
    if (!_synced) return;
    if (millis() - _lastSync >= NTP_SYNC_MS) _syncNTP();
}

void ClockManager::timeStr(char out[6]) const {
    if (!_synced) { strcpy(out, "--:--"); return; }
    time_t t;
    time(&t);
    struct tm* ti = localtime(&t);
    snprintf(out, 6, "%02d:%02d", ti->tm_hour, ti->tm_min);
}

void ClockManager::dateStr(char out[12]) const {
    static const char* MON[] = {
        "JAN","FEB","MAR","APR","MAY","JUN",
        "JUL","AUG","SEP","OCT","NOV","DEC"
    };
    if (!_synced) { strcpy(out, "---"); return; }
    time_t t;
    time(&t);
    struct tm* ti = localtime(&t);
    snprintf(out, 12, "%s %d", MON[ti->tm_mon], ti->tm_mday);
}
