#pragma once
// AlarmManager — alarms set from the app (BLE), stored in SPIFFS (/alarms.json).
// An alarm rings only when the clock is valid (synced via NTP): without a valid time
// alarms are skipped, and the app shows it through the "timeOk" status flag.

#include <Arduino.h>
#include <ArduinoJson.h>
#include <TimeLib.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "SPIFFS.h"
#include "Settings.h"
#include "assets/MelodyList.h"

#define ALARM_FILE          "/alarms.json"
#define ALARM_FIRE_WINDOW_S 120     // an alarm still rings if the loop was busy for up to 2 minutes

struct Alarm {
    bool    used;
    bool    on;
    uint8_t hour;
    uint8_t minute;
    uint8_t days;                   // bit 0 = Sunday ... bit 6 = Saturday; 0 = once
    uint8_t melody;
    bool    snooze;                 // snooze enabled (default off)
    char    msg[ALARM_MSG_MAX + 1];
};

static Alarm    _alarms[ALARM_MAX];
static uint32_t _alarmLastFired[ALARM_MAX];  // YYYYMMDD of the last ring, avoids double rings
static SemaphoreHandle_t _alarmMutex = nullptr;

// Snooze state
static int8_t   _snoozeIdx = -1;
static time_t   _snoozeUntil = 0;
static uint8_t  _snoozeCount = 0;

class AlarmLock {
  public:
    AlarmLock()  { xSemaphoreTake(_alarmMutex, portMAX_DELAY); }
    ~AlarmLock() { xSemaphoreGive(_alarmMutex); }
};

// The clock is valid once synced via NTP (TimeLib starts from 1970)
inline bool alarmTimeValid() {
    return year() >= 2024;
}

// Keep printable ASCII only: the display font has no accented chars
static void alarmSanitizeMsg(const char* in, char* out, size_t outSize) {
    size_t j = 0;
    for (size_t i = 0; in[i] != '\0' && j < outSize - 1; i++) {
        unsigned char c = (unsigned char)in[i];
        if (c >= 32 && c < 127) out[j++] = (char)c;
    }
    out[j] = '\0';
}

// ==================== Persistence ====================

static void alarmSaveLocked() {
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (uint8_t i = 0; i < ALARM_MAX; i++) {
        const Alarm& a = _alarms[i];
        if (!a.used) continue;
        JsonObject o = arr.add<JsonObject>();
        o["id"] = i;
        o["on"] = a.on;
        o["h"] = a.hour;
        o["m"] = a.minute;
        o["d"] = a.days;
        o["mel"] = a.melody;
        o["snz"] = a.snooze;
        o["msg"] = a.msg;
    }
    File f = SPIFFS.open(ALARM_FILE, FILE_WRITE);
    if (!f) { Serial.println("Alarms: cannot write " ALARM_FILE); return; }
    serializeJson(doc, f);
    f.close();
}

void alarmInit() {
    _alarmMutex = xSemaphoreCreateMutex();
    memset(_alarms, 0, sizeof(_alarms));
    memset(_alarmLastFired, 0, sizeof(_alarmLastFired));

    File f = SPIFFS.open(ALARM_FILE, "r");
    if (!f) return;  // no alarms yet
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, f);
    f.close();
    if (err) { Serial.println("Alarms: invalid " ALARM_FILE); return; }

    for (JsonObject o : doc.as<JsonArray>()) {
        int id = o["id"] | -1;
        if (id < 0 || id >= ALARM_MAX) continue;
        Alarm& a = _alarms[id];
        a.used   = true;
        a.on     = o["on"] | false;
        a.hour   = (o["h"] | 0) % 24;
        a.minute = (o["m"] | 0) % 60;
        a.days   = (o["d"] | 0) & 0x7F;
        a.melody = o["mel"] | 0;
        if (a.melody >= MELODY_COUNT) a.melody = 0;
        a.snooze = o["snz"] | false;
        alarmSanitizeMsg(o["msg"] | "", a.msg, sizeof(a.msg));
    }
    Serial.println("Alarms loaded");
}

// ==================== Edit (from BLE) ====================

uint8_t alarmCount() {
    AlarmLock lock;
    uint8_t n = 0;
    for (uint8_t i = 0; i < ALARM_MAX; i++) if (_alarms[i].used) n++;
    return n;
}

// k-th used alarm (0-based) as JSON; returns false if there is none
bool alarmToJson(uint8_t k, JsonObject out) {
    AlarmLock lock;
    for (uint8_t i = 0; i < ALARM_MAX; i++) {
        if (!_alarms[i].used) continue;
        if (k-- > 0) continue;
        const Alarm& a = _alarms[i];
        out["id"] = i;
        out["on"] = a.on;
        out["h"] = a.hour;
        out["m"] = a.minute;
        out["d"] = a.days;
        out["mel"] = a.melody;
        out["snz"] = a.snooze;
        out["msg"] = a.msg;
        return true;
    }
    return false;
}

// Create (id < 0) or update an alarm; returns its id, or -1 if invalid / no free slot
int alarmSet(JsonObjectConst in) {
    int id = in["id"] | -1;
    int h = in["h"] | -1, m = in["m"] | -1, mel = in["mel"] | -1;
    if (h < 0 || h > 23 || m < 0 || m > 59 || mel < 0 || mel >= MELODY_COUNT) return -1;

    AlarmLock lock;
    if (id < 0) {
        for (uint8_t i = 0; i < ALARM_MAX; i++) if (!_alarms[i].used) { id = i; break; }
        if (id < 0) return -1;  // full
    } else if (id >= ALARM_MAX) {
        return -1;
    }
    Alarm& a = _alarms[id];
    a.used   = true;
    a.on     = in["on"] | true;
    a.hour   = h;
    a.minute = m;
    a.days   = (in["d"] | 0) & 0x7F;
    a.melody = mel;
    a.snooze = in["snz"] | false;
    alarmSanitizeMsg(in["msg"] | "", a.msg, sizeof(a.msg));
    _alarmLastFired[id] = 0;
    if (_snoozeIdx == id) _snoozeIdx = -1;  // edited: forget a pending snooze
    alarmSaveLocked();
    return id;
}

bool alarmDelete(int id) {
    if (id < 0 || id >= ALARM_MAX) return false;
    AlarmLock lock;
    if (!_alarms[id].used) return false;
    memset(&_alarms[id], 0, sizeof(Alarm));
    _alarmLastFired[id] = 0;
    if (_snoozeIdx == id) _snoozeIdx = -1;
    alarmSaveLocked();
    return true;
}

// ==================== Scheduling (from the main loop) ====================

struct AlarmRing {
    int8_t  idx;        // -1 = nothing to ring
    uint8_t melody;
    bool    snooze;     // snooze allowed for this ring
    char    msg[ALARM_MSG_MAX + 1];
    uint8_t hour, minute;
};

// Returns the alarm (or snoozed alarm) that must ring now. Call at most once per second.
AlarmRing alarmCheckDue() {
    AlarmRing ring = { -1 };
    if (!alarmTimeValid()) return ring;

    AlarmLock lock;
    time_t t = now();

    // Snoozed alarm due again
    if (_snoozeIdx >= 0 && t >= _snoozeUntil) {
        int8_t i = _snoozeIdx;
        _snoozeIdx = -1;
        if (_alarms[i].used) {
            ring.idx = i;
        }
    }

    if (ring.idx < 0) {
        uint32_t today = (uint32_t)year(t) * 10000 + month(t) * 100 + day(t);
        int secOfDay = hour(t) * 3600 + minute(t) * 60 + second(t);
        uint8_t wdBit = 1 << (weekday(t) - 1);  // weekday(): 1 = Sunday

        for (uint8_t i = 0; i < ALARM_MAX; i++) {
            Alarm& a = _alarms[i];
            if (!a.used || !a.on || _alarmLastFired[i] == today) continue;
            if (a.days != 0 && !(a.days & wdBit)) continue;
            int at = a.hour * 3600 + a.minute * 60;
            if (secOfDay < at || secOfDay >= at + ALARM_FIRE_WINDOW_S) continue;

            _alarmLastFired[i] = today;
            if (a.days == 0) {  // one-shot: disable after ringing
                a.on = false;
                alarmSaveLocked();
            }
            _snoozeCount = 0;
            ring.idx = i;
            break;
        }
    }

    if (ring.idx >= 0) {
        const Alarm& a = _alarms[ring.idx];
        ring.melody = a.melody;
        ring.snooze = a.snooze && _snoozeCount < ALARM_SNOOZE_MAX_COUNT;
        ring.hour = a.hour;
        ring.minute = a.minute;
        strlcpy(ring.msg, a.msg, sizeof(ring.msg));
    }
    return ring;
}

void alarmSnooze(int8_t idx) {
    AlarmLock lock;
    _snoozeIdx = idx;
    _snoozeUntil = now() + ALARM_SNOOZE_MINUTES * 60;
    _snoozeCount++;
}

void alarmClearSnooze() {
    AlarmLock lock;
    _snoozeIdx = -1;
    _snoozeCount = 0;
}
