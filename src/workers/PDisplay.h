#pragma once

#include <Arduino.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>

#include "workers/FileMemorySettings.h"
#include "Utils.h"
#include "assets/PdisplaySprites.h"
//#include "assets/Font7Seg.h"
#include "assets/Font7Seg2.h"
#include "translations/lang.h"

class PDisplayClass {
  
public:

    String message = "";
    String errorMessage = "";
    String okMessage = "";
    String dateMessage = "";
    String weatherMessage = "";
    String clockMessage = "";
    String newsMessage = "";
    String quoteMessage = "";
    String quizMessage = "";
    String brandMessage = "";
    String switchMessage = " ";
    String melodyMessage = "";  // set by MelodyPlayer before entering mode 20

    bool enableClockMode = false;
    bool disableClockMode = false;

    bool displayBooted = false;
    bool wifiConfigured = false;
    bool initDone = false;          // segnale da main: initTask completato
    String blePinMessage = "";

    // Mostra PIN su richiesta (long press)
    bool showPinRequested = false;
    unsigned long pinDisplayStart = 0;
    uint8_t savedDisplayMode = 0;

    char szTime[9] = "";                // mm:ss\0
    char szMesg[MAX_MESG + 1] = "";
    uint8_t displayMode = 0;            // Initial and Current display mode

    void safeSetMesg(const char* src) {
        strncpy(szMesg, src, MAX_MESG);
        szMesg[MAX_MESG] = '\0';
    }

    void begin(MD_Parola &P){
        P.begin();
        P.setIntensity(config.ledIntensity); // set the brightness of the LED matrix display (from 0 to 15)
        P.displayClear();
        P.setInvert(false);
        P.setZone(0,  MAX_DEVICES - 4, MAX_DEVICES - 1);        // 0: zona testo
        P.setZone(1, MAX_DEVICES - 4, MAX_DEVICES - 1);         // 1: zona orologio
        P.displayZoneText(0, szMesg, PA_CENTER, config.ledDisplayTime, 0, PA_PRINT , PA_NO_EFFECT);
        P.displayZoneText(1, szTime, PA_CENTER, config.ledDisplayTime, PAUSE_TIME, PA_PRINT, PA_NO_EFFECT);

    }

    void displayLoop(MD_Parola &P, bool &buttonPressed){
        P.displayAnimate();

        // Gestione mostra PIN (long press)
        if (showPinRequested && pinDisplayStart == 0) {
            savedDisplayMode = displayMode;
            pinDisplayStart = millis();
            P.displayReset(0);
            P.setFont(0, nullptr);
            P.setPause(0, 1000);
            P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
            String pinMsg = String(bleDeviceName) + " - PIN: " + blePinMessage + "   ";
            safeSetMesg(pinMsg.c_str());
            Debug.println("Showing BLE PIN on display");
            return;
        }
        if (pinDisplayStart > 0) {
            if ((millis() - pinDisplayStart) >= PIN_DISPLAY_DURATION_MS) {
                pinDisplayStart = 0;
                showPinRequested = false;
                displayMode = savedDisplayMode;
                P.displayReset(0);
                Debug.println("PIN display timeout - restoring normal mode");
            }
            return;
        }

        // Melody mode: button stops playback and returns to clock
        #ifdef ENABLE_MELODY
        if (buttonPressed && displayMode == 20) {
            extern volatile bool _melodyAbort;
            _melodyAbort = true;  // signal MelodyPlayer task to stop
            buttonPressed = false;
            return;  // MelodyPlayer task will set displayMode = 1
        }
        #endif

        if (buttonPressed){
            P.displayReset(0); // Rest zone zero
            Debug.println("Switch Display Mode (button pressed)");
            P.setPause(0, 500);
            P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_UP);
            if (displayMode == 1){
                displayMode = nextDisplayMode(displayMode, true); 
            }else if(displayMode == 7){
                displayMode = config.isClock ? 1 : nextDisplayMode(1, true);
            }else{
                displayMode = nextDisplayMode(displayMode, true);
            }
            char *swMsgArray = &switchMessage[0];
            safeSetMesg(swMsgArray);
            buttonPressed = false;

        } else{
            if (P.getZoneStatus(0)) // se la zona 0 ha terminato
            {
                switch (displayMode)
                {
                    case 0: // Welcome Screen
                    {
                        Debug.println("Welcome Screen Display Mode");
                        P.setPause(0, 1000);
                        //P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_UP);
                        P.setTextEffect(0, PA_SPRITE, PA_SPRITE);
                        // Pacman 1 e 2 effect
                        P.setSpriteData(sprite[15].data, sprite[15].width, sprite[15].frames, sprite[9].data, sprite[9].width, sprite[9].frames);
                        displayMode = nextDisplayMode(displayMode);
                        safeSetMesg(tr->MAIN_POWERONMSG);
                        break;
                    }

                    case 1: // Clock
                    {
                        P.setFont(0, numeric7Seg2);
                        if (enableClockMode == true){
                            enableClockMode = false;
                            // Enter with random Sprite Effect
                            int randomSprite = random(SPRITE_RANDOM_SIZE);
                            P.setTextEffect(0, PA_SPRITE,PA_NO_EFFECT);
                            P.setSpriteData(sprite[randomSprite].data, sprite[randomSprite].width, sprite[randomSprite].frames, sprite[randomSprite].data, sprite[randomSprite].width, sprite[randomSprite].frames);
                        } else{
                            P.setTextEffect(0, PA_PRINT, PA_NO_EFFECT);
                        }
                        P.setPause(0, 0);

                        char *clockMsgArray = &clockMessage[0];
                        safeSetMesg(clockMsgArray);

                        if (disableClockMode == true) {
                            disableClockMode = false;
                            displayMode = nextDisplayMode(displayMode);
                            // Exit with random Sprite Effect
                            int randomSprite = random(SPRITE_RANDOM_SIZE);
                            P.setTextEffect(0, PA_NO_EFFECT, PA_SPRITE);
                            P.setSpriteData(sprite[randomSprite].data, sprite[randomSprite].width, sprite[randomSprite].frames, sprite[randomSprite].data, sprite[randomSprite].width, sprite[randomSprite].frames);
                        }
                        break;
                    }

                    case 2: // Date
                    {
                        Debug.println("Date Display Mode:");
                        Debug.println(dateMessage);
                        P.setFont(0, nullptr);
                        P.setPause(0, 1000);
                        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_DOWN);
                        displayMode = nextDisplayMode(displayMode);
                        char *dateMsgArray = &dateMessage[0];
                        safeSetMesg(dateMsgArray);
                        break;
                    }

                    case 3: // Weather
                    {
                        Debug.println("Weather Display Mode:");
                        Debug.println(weatherMessage);
                        P.setFont(0, nullptr);
                        P.setPause(0, 1000);
                        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_UP);
                        displayMode = nextDisplayMode(displayMode);
                        char *weatherMsgArray = &weatherMessage[0];
                        safeSetMesg(weatherMsgArray);
                        break;
                    }

                    case 4: // News
                    {
                        Debug.println("News Display Mode:");
                        Debug.println(newsMessage);
                        P.setFont(0, nullptr);
                        P.setPause(0, 1000);
                        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_DOWN);
                        displayMode = nextDisplayMode(displayMode);
                        char *newsMsgArray = &newsMessage[0];
                        safeSetMesg(newsMsgArray);
                        break;
                    }

                    case 5: // Daily Quote
                    {
                        Debug.println("DailyQuote Display Mode:");
                        Debug.println(quoteMessage);
                        P.setFont(0, nullptr);
                        P.setPause(0, 1000);
                        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_UP);
                        displayMode = nextDisplayMode(displayMode);
                        char *dQuoteMsgArray = &quoteMessage[0];
                        safeSetMesg(dQuoteMsgArray);
                        break;
                    }

                    case 6: // Daily Quiz
                    {
                        Debug.println("DailyQuiz Display Mode:");
                        Debug.println(quizMessage);
                        P.setFont(0, nullptr);
                        P.setPause(0, 1000);
                        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_DOWN);
                        displayMode = nextDisplayMode(displayMode);
                        char *dQuizMsgArray = &quizMessage[0];
                        safeSetMesg(dQuizMsgArray);
                        break;
                    }

                    case 7: // Brand (Message)
                    {
                        Debug.println("Brand Display Mode:");
                        Debug.println(brandMessage);
                        P.setFont(0, nullptr);
                        P.setPause(0, 1000);
                        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_DOWN);
                        displayMode = nextDisplayMode(displayMode);
                        char *dBrandMsgArray = &brandMessage[0];
                        safeSetMesg(dBrandMsgArray);
                        break;
                    }

                    #ifdef ENABLE_MELODY
                    case 20: // Melody Mode — continuous scroll, no auto-advance
                    {
                        P.setFont(0, nullptr);
                        P.setPause(0, 0);
                        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
                        char* melodyMsgPtr = &melodyMessage[0];
                        safeSetMesg(melodyMsgPtr);
                        // Do NOT call nextDisplayMode() — stays in mode 20
                        // until MelodyPlayer task sets displayMode = 1
                        break;
                    }
                    #endif

                    case 98: // OK Message
                    {
                        Debug.println("OK Message Display Mode:");
                        Debug.println(okMessage);
                        P.setFont(0, nullptr);
                        P.setPause(0, 1000);
                        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_UP);
                        displayMode = nextDisplayMode(displayMode);
                        char *okMsgArray = &okMessage[0];
                        safeSetMesg(okMsgArray);
                        break;
                    }

                    case 10: // No WiFi - Connect Message (loops on itself)
                    {
                        Debug.println("Connect Message Display Mode (no WiFi)");
                        P.setFont(0, nullptr);
                        P.setPause(0, 2000);
                        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
                        String connectMsg = String(" ") + bleDeviceName + " - PIN: " + blePinMessage + " - Configura WiFi con FreeClock App ";
                        safeSetMesg(connectMsg.c_str());
                        // stays in mode 10 - no cycling
                        break;
                    }

                    case 99: // Error Message
                    {
                        Debug.println("Error Message Display Mode");
                        P.setFont(0, nullptr);
                        P.setPause(0, 1000);
                        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_UP);
                        char *errMsgArray = &errorMessage[0];
                        safeSetMesg(errMsgArray);
                        break;
                    }

                    default: // None
                    {
                        Debug.println("Default Display Mode");
                        P.setFont(0, nullptr);
                        P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
                        safeSetMesg("DisplayMode Default");
                        break; 
                    }
                }
                P.displayReset(0); // Rest zone zero
            }
        }
       

        
    }

    int nextDisplayMode(int currentDisplayMode, bool forceWithTouch = false){
        // Default: clock
        int nextDisplayMode = 1;
        switch (currentDisplayMode)
        {
            
            case 1: // Clock --> next: Calendar or Weather or news or quote or quiz or brand or clock;
            {
                if (config.isCalendar && (config.isCalAS || forceWithTouch)){
                    nextDisplayMode = 2;
                    break;
                }
                if (config.isWeather && (config.isWeaAS || forceWithTouch)){
                    nextDisplayMode = 3;
                    break;
                }
                if (config.isNews && (config.isNewsAS || forceWithTouch)){
                    nextDisplayMode = 4;
                    break;
                    
                }
                if (config.isQuote && (config.isQuoteAS || forceWithTouch)){
                    nextDisplayMode = 5;
                    break;
                }
                if (config.isQuiz && (config.isQuizAS || forceWithTouch)){
                    nextDisplayMode = 6;
                    break;
                }
                if (config.isBrand && (config.isBrandAS || forceWithTouch)){
                    nextDisplayMode = 7;
                    break;
                }
                //enableClockMode = true;
                break;
            }
            case 2: // Calendar --> next: Weather or News or quote or quiz or brand or Clock;
            {
                if (config.isWeather && (config.isWeaAS || forceWithTouch)){
                    nextDisplayMode = 3;
                    break;
                }
                if (config.isNews && (config.isNewsAS || forceWithTouch)){
                    nextDisplayMode = 4;
                    break;
                }
                if (config.isQuote && (config.isQuoteAS || forceWithTouch)){
                    nextDisplayMode = 5;
                    break;
                }
                if (config.isQuiz && (config.isQuizAS || forceWithTouch)){
                    nextDisplayMode = 6;
                    break;
                }
                if (config.isBrand && (config.isBrandAS || forceWithTouch)){
                    nextDisplayMode = 7;
                    break;
                }
                enableClockMode = true;
                break;
            }
            case 3: // Weather --> next: news or quote or quiz or brand or clock itself;
            {
                if (config.isNews && (config.isNewsAS || forceWithTouch)){
                    nextDisplayMode = 4;
                    break;
                }
                if (config.isQuote && (config.isQuoteAS || forceWithTouch)){
                    nextDisplayMode = 5;
                    break;
                }
                if (config.isQuiz && (config.isQuizAS || forceWithTouch)){
                    nextDisplayMode = 6;
                    break;
                }
                if (config.isBrand && (config.isBrandAS || forceWithTouch)){
                    nextDisplayMode = 7;
                    break;
                }
                enableClockMode = true;
                break;
            }
            case 4: // News --> next: quote or quiz or brand or Clock;
            {
                if (config.isQuote && (config.isQuoteAS || forceWithTouch)){
                    nextDisplayMode = 5;
                    break;
                }
                if (config.isQuiz && (config.isQuizAS || forceWithTouch)){
                    nextDisplayMode = 6;
                    break;
                }
                if (config.isBrand && (config.isBrandAS || forceWithTouch)){
                    nextDisplayMode = 7;
                    break;
                }
                enableClockMode = true;
                break;
            }
            case 5: // Quote --> next: quiz or brand Clock;
            {
                if (config.isQuiz && (config.isQuizAS || forceWithTouch)){
                    nextDisplayMode = 6;
                    break;
                }
                if (config.isBrand && (config.isBrandAS || forceWithTouch)){
                    nextDisplayMode = 7;
                    break;
                }
                enableClockMode = true;
                break;
            }
            case 6: // Quiz --> next: brand or Clock;
            {
                if (config.isBrand && (config.isBrandAS || forceWithTouch)){
                    nextDisplayMode = 7;
                    break;
                }
                enableClockMode = true;
                break;
            }
            case 7: // Brand --> next: Clock;
            {
                enableClockMode = true;
                break;
            }
            case 98: // OK Message --> next: Clock;
            {
                enableClockMode = true;
                break;
            }
        }

        // Se clock è disabilitato e staremmo tornando a clock, trovare il primo modo abilitato
        if (nextDisplayMode == 1 && !config.isClock) {
            enableClockMode = false;
            if      (config.isCalendar && (config.isCalAS  || forceWithTouch)) nextDisplayMode = 2;
            else if (config.isWeather  && (config.isWeaAS  || forceWithTouch)) nextDisplayMode = 3;
            else if (config.isNews     && (config.isNewsAS || forceWithTouch)) nextDisplayMode = 4;
            else if (config.isQuote    && (config.isQuoteAS|| forceWithTouch)) nextDisplayMode = 5;
            else if (config.isQuiz     && (config.isQuizAS || forceWithTouch)) nextDisplayMode = 6;
            else if (config.isBrand    && (config.isBrandAS|| forceWithTouch)) nextDisplayMode = 7;
        }

        return nextDisplayMode;
    }
    
    // Display Booting Sequence: main message and loading
    void displayBootLoop(MD_Parola &P){
        P.displayAnimate();
        if (P.getZoneStatus(0)) // se la zona 0 ha terminato
        {
            switch (displayMode)
            {
                case 0: // Welcome Screen
                {
                    Debug.println("Welcome Screen Display Mode");
                    P.setPause(0, 1000);
                    //P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_UP);
                    P.setTextEffect(0, PA_SPRITE, PA_SPRITE);
                    // Pacman 1 e 2 effect
                    P.setSpriteData(sprite[15].data, sprite[15].width, sprite[15].frames, sprite[9].data, sprite[9].width, sprite[9].frames);
                    displayMode = 1;
                    safeSetMesg(tr->MAIN_POWERONMSG);
                    break;
                }

                case 1: // Loading
                {
                    Debug.println("Loading Display Mode");
                    P.setPause(0, 500);
                    //P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_UP);
                    P.setTextEffect(0, PA_SPRITE, PA_SPRITE);
                    // Walker
                    P.setSpriteData(sprite[0].data, sprite[0].width, sprite[0].frames, sprite[0].data, sprite[0].width, sprite[0].frames);
                    displayMode = 2;
                    safeSetMesg("_____");
                    break;
                }

                case 2: // Loading 2
                {
                    Debug.println("Loading2 Display Mode");
                    P.setPause(0, 500);
                    //P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_UP);
                    P.setTextEffect(0, PA_SPRITE, PA_SPRITE);
                    // Walker
                    P.setSpriteData(sprite[0].data, sprite[0].width, sprite[0].frames, sprite[0].data, sprite[0].width, sprite[0].frames);
                    safeSetMesg("_____");
                    // END boot display sequence;
                    if (wifiConfigured == false){
                        displayMode = 3;
                    }else{
                        displayMode = 5; // Attende il task di init (WiFi + NTP + dati)
                    }
                    break;
                }

                case 5: // Loading: attende il completamento del task di init
                {
                    if (initDone) {
                        Debug.println("Init completato, fine boot");
                        displayMode = 4;
                    } else {
                        // Continua ad animare il loading finché initTask non termina
                        P.setTextEffect(0, PA_SPRITE, PA_SPRITE);
                        P.setSpriteData(sprite[0].data, sprite[0].width, sprite[0].frames,
                                        sprite[0].data, sprite[0].width, sprite[0].frames);
                        safeSetMesg("_____");
                        // stays in 5
                    }
                    break;
                }

                case 3: // Please connect to wifi message
                {
                    
                    Debug.println("Connect Message Display Mode");
                    P.setFont(0, nullptr);
                    P.setPause(0, 1000);
                    P.setTextEffect(0, PA_SCROLL_LEFT, PA_NO_EFFECT);
                    String connectMessage = String(" ") + bleDeviceName + " - PIN: " + blePinMessage + " - Configura WiFi con FreeClock App ";
                    char *errMsgArray = &connectMessage[0];
                    safeSetMesg(errMsgArray);
                    displayMode = 4;
                    break;
                }

                case 4: // Display end Booting sequence
                {
                    
                    displayBooted = true;
                    break;
                }

                default: // ???
                {
                    Debug.println("Default Display Mode Boot");
                    P.setTextEffect(0, PA_SCROLL_LEFT, PA_SCROLL_LEFT);
                    
                    safeSetMesg("DisplayMode Default");
                    break; 
                }
            }
            P.displayReset(0); // Rest zone zero
        }
    }
};

PDisplayClass PDisplay;