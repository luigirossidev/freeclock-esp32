#pragma once
// MelodyPlayer — FreeRTOS task (Core 0) that plays melodies and scrolls a message
// on the LED matrix display. Triggered via BLE; stopped by physical button press.

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "assets/MelodyList.h"
// PDisplay is defined globally in main.cpp; PDisplayClass is declared via PDisplay.h
// which is always included before MelodyPlayer.h in the compilation unit.
extern class PDisplayClass PDisplay;

// ---- Public request struct ----
struct MelodyRequest {
    uint8_t melodyId;
    char    message[256];  // fixed buffer — no heap allocation
    uint16_t repeatCount;  // number of times to play the melody (0 = play once)
};

// ---- Global state (accessible from main.cpp, PDisplay.h, BLEConfig.h) ----
QueueHandle_t   _melodyQueue  = nullptr;
volatile bool   _melodyActive = false;   // true while playing or showing message
volatile bool   _melodyAbort  = false;   // set from any core to stop

// ---- Internal helpers ----
namespace {

// Delay that can be interrupted by _melodyAbort; returns false if aborted
static bool melodyAbortableDelay(uint32_t ms) {
    uint32_t start = millis();
    while ((millis() - start) < ms) {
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

        // --- 1. Resolve melody from PROGMEM index ---
        if (req.melodyId >= MELODY_COUNT) {
            _melodyActive = false;
            continue;
        }
        MelodyInfo info;
        memcpy_P(&info, &MELODY_LIST[req.melodyId], sizeof(MelodyInfo));

        // --- 2. Signal display: enter melody mode 20 ---
        PDisplay.melodyMessage = String(req.message);
        PDisplay.displayMode   = 20;

        // --- 3. Play melody N times ---
        uint16_t reps = (req.repeatCount == 0) ? 1 : req.repeatCount;
        int wholenote = (60000 * 4) / info.tempo;

        for (uint8_t r = 0; r < reps && !_melodyAbort; r++) {
            for (int n = 0; n < info.noteCount && !_melodyAbort; n++) {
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

        // --- 4. Stop buzzer; keep message scrolling until abort or new request ---
        ledcWrite(5, 0);

        while (!_melodyAbort && uxQueueMessagesWaiting(_melodyQueue) == 0) {
            vTaskDelay(pdMS_TO_TICKS(50));
        }

        // --- 5. Restore display to clock mode ---
        _melodyActive = false;
        PDisplay.displayMode = 1;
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
