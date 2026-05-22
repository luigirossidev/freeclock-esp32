#pragma once

#include <Arduino.h>
#include "Settings.h"
#include "Debug.h"

static bool _buttonLastState = HIGH;         // HIGH = rilasciato (INPUT_PULLUP)
static bool _buttonStableState = HIGH;
static unsigned long _buttonDebounceTime = 0;
static unsigned long _buttonPressStart = 0;
static bool _longPressTriggered = false;

void buttonSetup() {
    pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void buttonLoop(bool &shortPress, bool &longPress) {
    bool reading = digitalRead(BUTTON_PIN);

    // Debounce
    if (reading != _buttonLastState) {
        _buttonDebounceTime = millis();
    }
    _buttonLastState = reading;

    if ((millis() - _buttonDebounceTime) < BUTTON_DEBOUNCE_MS) {
        return;
    }

    // Stato stabile cambiato
    if (reading != _buttonStableState) {
        _buttonStableState = reading;

        if (_buttonStableState == LOW) {
            // Pulsante appena premuto
            _buttonPressStart = millis();
            _longPressTriggered = false;
            Debug.println("[BUTTON] GPIO" + String(BUTTON_PIN) + " premuto");
        } else {
            // Pulsante appena rilasciato
            if (!_longPressTriggered && _buttonPressStart > 0) {
                // Short press (rilasciato prima dei 5s)
                shortPress = true;
                Debug.println("[BUTTON] Short press rilevato");
            } else {
                Debug.println("[BUTTON] Rilasciato dopo long press");
            }
            _buttonPressStart = 0;
        }
    }

    // Controllo long press mentre il pulsante resta premuto
    if (_buttonStableState == LOW && !_longPressTriggered && _buttonPressStart > 0) {
        if ((millis() - _buttonPressStart) >= BUTTON_LONG_PRESS_MS) {
            longPress = true;
            _longPressTriggered = true;  // Evita trigger multipli
            Debug.println("[BUTTON] Long press rilevato (5s) -> mostra PIN");
        }
    }
}
