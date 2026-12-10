#pragma once
#include <Arduino.h>

// Display language, selectable at runtime (BLE "General" characteristic, key "lang").
// To add a new language: add a Strings table in lang.cpp and register it in LANGUAGES[].
// Display font is ASCII only: use plain letters (e.g. "Lunedi'" instead of accented chars).

struct Strings {
    const char* code;                 // ISO 639-1 code, also sent to OpenWeatherMap (&lang=)

    // Main
    const char* MAIN_POWERONMSG;      // max 5 letters
    const char* NEWS_TITLEMSG;
    const char* QUOTE_TITLEMSG;
    const char* QUIZ_TITLEMSG;
    const char* QUIZ_SOLUTIONMSG;
    const char* QUIZ_SOLUTION_NONE_MSG;

    // Weather
    const char* OPENWEATHER_HIGHLOW;
    const char* OPENWEATHER_HUMIDITY;
    const char* OPENWEATHER_WIND;
    const char* OPENWEATHER_PRESSURE;
    const char* WIND_DIRECTIONS[16];  // N, NNE, NE, ... clockwise in 22.5 degree steps

    // Calendar
    const char* DAYS[7];              // Sunday first (TimeLib weekday() 1..7)
    const char* MONTHS[12];           // January first

    // Alarms
    const char* ALARM_TITLEMSG;       // shown with the time when the alarm has no message
    const char* ALARM_SNOOZEDMSG;     // followed by the snooze minutes
};

// Currently active strings (never null: defaults to Italian)
extern const Strings* tr;

// Activate a language by code. Unknown codes fall back to Italian; returns false in that case.
bool setLanguage(const String& code);

// True if the code matches a built-in language
bool isSupportedLanguage(const String& code);
