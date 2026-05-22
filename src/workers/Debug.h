#ifndef Debug_h
#define Debug_h

#include <Arduino.h>
#include "Settings.h"

class DebugClass {
  
public:

    void begin(){
        Serial.begin(115200);
        Serial.println();
        Serial.println("\nStarting freeclock software on " + String(ARDUINO_BOARD));
                   
    }

    void print(const String &s){
        if (SERIALDEBUG_ENABLED == true){
            Serial.print(s);
        }
    }
    void println(const String &s){
        if (SERIALDEBUG_ENABLED == true){
            Serial.println(s);
        }
    }
    
};

DebugClass Debug;
#endif