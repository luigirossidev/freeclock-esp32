/*
   __                    _            _    
  / _|                  | |          | |   
 | |_ _ __ ___  ___  ___| | ___   ___| | __
 |  _| '__/ _ \/ _ \/ __| |/ _ \ / __| |/ /
 | | | | |  __/  __/ (__| | (_) | (__|   < 
 |_| |_|  \___|\___|\___|_|\___/ \___|_|\_\
                                           
                                           - Settings
*/

#pragma once
#include <Arduino.h>

const char FIRMWARE_VERSION[] = "2.2.0";     // Version showed in mobile app
const int  FIRMWARE_CODE      = 14;           // Integer for OTA (increment in each version)

boolean SERIALDEBUG_ENABLED = true;         // Enable messages on serial monitor

////////////////////////////////////////////////////////////////////////////////////////////////////////////////// HARDWARE
// Display Settings ESP32
// VCC -> Vin (5V)
// GND -> GND
// DIN -> GPIO23
// CS  -> GPIO21 
// CLK -> GPIO18
    const int pinCS = 21;
// Parola Display
    #define HARDWARE_TYPE MD_MAX72XX::FC16_HW
    #define MAX_DEVICES 4                                           // Define the number of displays connected
    #define PAUSE_TIME  0
    #define MAX_MESG   600

// BLE & WiFi
    char bleDeviceName[20] = "";                                    // Generated at runtime: "FreeClock-XXXX"
    const char default_WIFI_SSID[] = "";
    const char default_WIFI_PASSWORD[] = "";
    const uint32_t default_BLE_PIN = 0;                             // Generated at first boot (0 = not generated yet)

// Physical Button (between GPIO26 and GND, uses INPUT_PULLUP)
    const int BUTTON_PIN = 26;                                      // GPIO26
    const unsigned long BUTTON_LONG_PRESS_MS = 5000;                // 5s per long press (mostra PIN)
    const unsigned long BUTTON_DEBOUNCE_MS = 50;                    // debounce
    const unsigned long PIN_DISPLAY_DURATION_MS = 10000;            // mostra PIN per 10 secondi

// Sound - Passive Buzzer
    #define ENABLE_SOUND
    #ifdef ENABLE_SOUND
        #define BUZZER_PIN 5
    #endif

// Melody archive (requires ENABLE_SOUND)
    #ifdef ENABLE_SOUND
        #define ENABLE_MELODY
    #endif

// Alarms (require ENABLE_MELODY)
    #ifdef ENABLE_MELODY
        #define ENABLE_ALARMS
    #endif
    #define ALARM_MAX               10                              // max number of alarms
    #define ALARM_MSG_MAX           48                              // max message length (chars)
    const unsigned long ALARM_RING_MAX_MS   = 30UL * 60UL * 1000UL; // melody loops for at most 30 minutes
    const unsigned long ALARM_STOP_PRESS_MS = 2000;                 // with snooze enabled: hold 2s to stop
    const int ALARM_SNOOZE_MINUTES          = 9;
    const int ALARM_SNOOZE_MAX_COUNT        = 3;                    // after 3 snoozes the button just stops

////////////////////////////////////////////////////////////////////////////////////////////////////////////////// GENERAL
    boolean default_ENABLE_CLOCK = true;
    boolean default_ENABLE_CLOCK_AUTOSCROLL = true;                    
    boolean default_ENABLE_CALENDAR = true;
    boolean default_ENABLE_CALENDAR_AUTOSCROLL = true;
    boolean default_ENABLE_WEATHER  = false;
    boolean default_ENABLE_WEATHER_AUTOSCROLL = false;
    boolean default_ENABLE_NEWS = false;
    boolean default_ENABLE_NEWS_AUTOSCROLL = false;
    boolean default_ENABLE_BRAND = true;
    boolean default_ENABLE_BRAND_AUTOSCROLL = true;
    boolean default_ENABLE_DAILY_QUOTE = true;
    boolean default_ENABLE_DAILY_QUOTE_AUTOSCROLL = true;
    boolean default_ENABLE_DAILY_QUIZ = true;
    boolean default_ENABLE_DAILY_QUIZ_AUTOSCROLL = true;
    int default_SERVICES_DATA_REFRESH = 15;                     // Time in minutes between data refresh (default 15 minutes)

////////////////////////////////////////////////////////////////////////////////////////////////////////////////// TIME AND WEATHER
    String default_LANGUAGE = "it";                                    // Display language: "it", "en", "es" (selectable from the app)
    String default_TIMEZONE = "CET-1CEST,M3.5.0,M10.5.0/3";      // POSIX Timezone string (Europe/Rome). L'app invia direttamente la stringa POSIX.
    boolean default_IS_24HOUR = true;                           // 23:00 millitary 24 hour clock
    boolean default_IS_PM = false;                              // Show PM indicator on Clock when in AM/PM mode
    boolean default_FLASH_ON_SECONDS = true;                      // Flash on and off as a seconds indicator
    String default_W_APIKEY = "5ebca65fe8e5c9f3b2407da7b1ae03df"; // Your API Key from https://openweathermap.org/     //API DI MICHELE
                                                        // Default City Location (use https://openweathermap.org/find to find city ID)
    int default_W_CITYIDs[] = { 3183273 };                      //Only USE ONE for weather marquee //ALIFE
    boolean default_SHOW_CITY = true;
    boolean default_SHOW_CONDITION = true;
    boolean default_SHOW_HUMIDITY = true;
    boolean default_SHOW_HIGHLOW = true;
    boolean default_SHOW_WIND = false;
    boolean default_SHOW_WINDDIR = false;
    boolean default_SHOW_PRESSURE = false;
    boolean default_IS_METRIC = true;                           // false = Imperial and true = Metric

////////////////////////////////////////////////////////////////////////////////////////////////////////////////// NEWS
    String default_NEWS_API_KEY = "cbd3abf225b74932a0d4b729259d2a34";   // Get your News API Key from https://newsapi.org
    String default_NEWS_SOURCE = "ansa";                                // https://newsapi.org/sources to get full list of news sources available 

////////////////////////////////////////////////////////////////////////////////////////////////////////////////// BRAND
    String default_BRAND_TEXT = "FreeClock - Your Smart Clock!";

////////////////////////////////////////////////////////////////////////////////////////////////////////////////// QUOTE AND QUIZ
    String default_DAILY_QUOTE_URL = "https://freeclock.matesemakers.it";         // URL of fei webapp: https://freeclock.matesemakers.it
    String default_DAILY_QUIZ_URL = "https://freeclock.matesemakers.it";          // URL of fei webapp: https://freeclock.matesemakers.it
    int default_DAILY_QUIZ_SOLUTION_HOUR = 18;                          // the hour to display solution (>24 to always display)

////////////////////////////////////////////////////////////////////////////////////////////////////////////////// DISPLAY
    int default_DISPLAY_INTENSITY = 2;                          // (This can be set from 0 - 15)
    int default_DISPLAY_SPEED_TIME = 40;                        // Speed of the transition text
    int default_MINUTES_TO_SCROLL = 5;                          // Time in minutes between scrolling data (default 1 minutes and max is 10) 
    String default_DISPLAY_TURN_ON = "05:30";                   // 24 Hour Format HH:MM -- Leave blank for always on. (ie 05:30)
    String default_DISPLAY_TURN_OFF = "23:00";                  // 24 Hour Format HH:MM -- Leave blank for always on. Both must be set to work.

