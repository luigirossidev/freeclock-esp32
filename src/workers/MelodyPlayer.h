#pragma once
// MelodyPlayer — FreeRTOS task (Core 0) that plays melodies and scrolls a message
// on the LED matrix display. Triggered via BLE (jukebox) or by an alarm.
// Jukebox: stopped by the main loop on button press.
// Alarm:   the task itself polls the button every 10 ms, so it reacts even while
//          the main loop is blocked (e.g. HTTPS requests).

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "assets/MelodyList.h"
#include "Settings.h"
// PDisplay is defined globally in main.cpp; PDisplayClass is declared via PDisplay.h
// which is always included before MelodyPlayer.h in the compilation unit.
extern class PDisplayClass PDisplay;

// ---- Public request struct ----
// Button handling while playing
#define MELODY_BTN_MAINLOOP 0   // jukebox: the main loop stops playback on button press
#define MELODY_BTN_STOP     1   // alarm: any press stops
#define MELODY_BTN_SNOOZE   2   // alarm: short press = snooze, long press = stop

// How a timed (alarm) playback ended
#define MELODY_END_NONE     0
#define MELODY_END_STOP     1   // stopped by button
#define MELODY_END_SNOOZE   2   // snoozed by button
#define MELODY_END_TIMEOUT  3   // maxDurationMs elapsed
#define MELODY_END_ABORT    4   // aborted by code (e.g. another request)

struct MelodyRequest {
    uint8_t melodyId;
    char    message[256];   // fixed buffer — no heap allocation
    uint16_t repeatCount;   // number of times to play the melody (0 = play once)
    uint32_t maxDurationMs; // > 0: loop the melody until this time elapses (alarm)
    uint8_t  buttonMode;    // MELODY_BTN_*
    uint32_t seq;           // request id, reported back in _melodyDoneSeq
};

// ---- Global state (accessible from main.cpp, PDisplay.h, BLEConfig.h) ----
QueueHandle_t   _melodyQueue  = nullptr;
volatile bool   _melodyActive = false;   // true while playing or showing message
volatile bool   _melodyAbort  = false;   // set from any core to stop
volatile uint32_t _melodyDoneSeq = 0;    // seq of the last finished request
volatile uint8_t  _melodyEndReason = MELODY_END_NONE;  // how the last request ended

// ---- Internal helpers ----
namespace {

// ---- Button polling for alarms (runs inside the task) ----
static uint8_t  _btnMode = MELODY_BTN_MAINLOOP;
static bool     _btnRaw = false;        // true = pressed (INPUT_PULLUP -> LOW)
static bool     _btnStable = false;
static uint32_t _btnChangeAt = 0;
static uint32_t _btnDownAt = 0;
static bool     _btnArmed = false;      // a press started during this playback

static void buttonPollReset() {
    _btnRaw = _btnStable = (digitalRead(BUTTON_PIN) == LOW);  // ignore a press already in progress
    _btnChangeAt = millis();
    _btnArmed = false;
}

static void buttonPoll() {
    if (_btnMode == MELODY_BTN_MAINLOOP || _melodyAbort) return;
    bool raw = (digitalRead(BUTTON_PIN) == LOW);
    uint32_t now = millis();
    if (raw != _btnRaw) { _btnRaw = raw; _btnChangeAt = now; return; }
    if ((now - _btnChangeAt) < BUTTON_DEBOUNCE_MS) return;

    if (raw != _btnStable) {
        _btnStable = raw;
        if (raw) {                       // pressed
            _btnArmed = true;
            _btnDownAt = now;
            if (_btnMode == MELODY_BTN_STOP) {
                _melodyEndReason = MELODY_END_STOP;
                _melodyAbort = true;
            }
        } else if (_btnArmed && _btnMode == MELODY_BTN_SNOOZE) {  // released before the long press
            _melodyEndReason = MELODY_END_SNOOZE;
            _melodyAbort = true;
        }
        return;
    }
    if (_btnStable && _btnArmed && _btnMode == MELODY_BTN_SNOOZE &&
        (now - _btnDownAt) >= ALARM_STOP_PRESS_MS) {
        _melodyEndReason = MELODY_END_STOP;
        _melodyAbort = true;
    }
}

// Delay that can be interrupted by _melodyAbort; returns false if aborted
static bool melodyAbortableDelay(uint32_t ms) {
    uint32_t start = millis();
    while ((millis() - start) < ms) {
        buttonPoll();
        if (_melodyAbort) return false;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    return true;
}

static void melodyPlayerTask(void* param) {
    MelodyRequest req;
    for (;;) {
        // Block indefinitely until a request arrives
        if (xQueueReceive(_melodyQueue, &req, portMAX_DELAY) != pdTRUE) continue;

        _melodyAbort  = false;
        _melodyActive = true;
        _melodyEndReason = MELODY_END_NONE;
        _btnMode = req.buttonMode;
        buttonPollReset();

        // --- 1. Resolve melody from PROGMEM index ---
        if (req.melodyId >= MELODY_COUNT) {
            _melodyActive = false;
            _melodyDoneSeq = req.seq;
            continue;
        }
        MelodyInfo info;
        memcpy_P(&info, &MELODY_LIST[req.melodyId], sizeof(MelodyInfo));

        // --- 2. Signal display: enter melody mode 20 ---
        PDisplay.melodyMessage = String(req.message);
        PDisplay.displayMode   = 20;

        // --- 3. Play melody N times, or in loop until maxDurationMs (alarm) ---
        uint16_t reps = (req.repeatCount == 0) ? 1 : req.repeatCount;
        bool timed = (req.maxDurationMs > 0);
        uint32_t startMs = millis();
        int wholenote = (60000 * 4) / info.tempo;

        for (uint32_t r = 0; !_melodyAbort; r++) {
            if (timed ? (millis() - startMs >= req.maxDurationMs) : (r >= reps)) break;
            if (timed && r > 0 && !melodyAbortableDelay(1000)) break;  // short pause between loops
            for (int n = 0; n < info.noteCount && !_melodyAbort; n++) {
                if (timed && (millis() - startMs >= req.maxDurationMs)) break;
                // On ESP32, PROGMEM is memory-mapped — direct dereference is safe
                int pitch   = info.data[n * 2];
                int divider = info.data[n * 2 + 1];

                bool dotted = (divider < 0);
                int absdiv  = abs(divider);
                int noteDur = (absdiv > 0) ? (wholenote / absdiv) : 50;
                if (dotted) noteDur = (int)(noteDur * 1.5f);

                // Play or silence
                if (pitch == REST) {
                    ledcWrite(5, 0);
                } else {
                    ledcWriteTone(5, (double)pitch);
                }

                // Sound for 90%, silence for 10%
                if (!melodyAbortableDelay((uint32_t)(noteDur * 0.9f))) break;
                ledcWrite(5, 0);
                if (!melodyAbortableDelay((uint32_t)(noteDur * 0.1f))) break;
            }
        }

        // --- 4. Stop buzzer ---
        ledcWrite(5, 0);

        if (timed) {
            // Alarm: ends with the melody (button or timeout)
            if (_melodyEndReason == MELODY_END_NONE)
                _melodyEndReason = _melodyAbort ? MELODY_END_ABORT : MELODY_END_TIMEOUT;
        } else {
            // Jukebox: keep message scrolling until abort or new request
            while (!_melodyAbort && uxQueueMessagesWaiting(_melodyQueue) == 0) {
                vTaskDelay(pdMS_TO_TICKS(50));
            }
        }

        // --- 5. Restore display to clock mode ---
        _btnMode = MELODY_BTN_MAINLOOP;
        PDisplay.displayMode = 1;
        _melodyActive = false;
        _melodyDoneSeq = req.seq;
    }
}

} // namespace

// ---- Public API ----

inline void melodyPlayerInit() {
    _melodyQueue = xQueueCreate(1, sizeof(MelodyRequest));
    xTaskCreatePinnedToCore(
        melodyPlayerTask,   // task function
        "melodyTask",       // name
        4096,               // stack (bytes)
        nullptr,            // parameters
        2,                  // priority (above loop default of 1)
        nullptr,            // handle — not needed
        0                   // Core 0 (display/loop runs on Core 1)
    );
}

inline void melodyPlayerAbort() {
    _melodyAbort = true;
}

inline bool melodyPlayerIsActive() {
    return _melodyActive;
}
