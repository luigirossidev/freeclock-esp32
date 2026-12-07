#include "workers/FileMemorySettings.h"
#include "services/OpenWeatherMapClient.h"
#include "services/TimeDB.h"
#include "services/NewsApiClient.h"
#include "services/DailyQuoteApiClient.h"
#include "services/DailyQuizApiClient.h"

#include "workers/Debug.h"
#include "workers/PDisplay.h"
#include "workers/WeatherAndTime.h"
#include "workers/News.h"
#include "workers/DailyQuote.h"
#include "workers/DailyQuiz.h"

#include "workers/BLEConfig.h"
#include "workers/OTAHelper.h"
#ifdef ENABLE_MELODY
    #include "workers/MelodyPlayer.h"
#endif
#include "workers/PhysicalButton.h"

#include "workers/Utils.h"
#include "translations/lang.h"
#include <WiFi.h>

#ifdef ENABLE_SOUND
    #include "assets/effects/SoundEffects.h"
    bool connectionSound = false;
    bool solutionSound = false;
#endif


MD_Parola P = MD_Parola(HARDWARE_TYPE, pinCS, MAX_DEVICES);
//TODO: correggere default_W_CITYIDs qui
OpenWeatherMapClient weatherClient(config.WAPIKEY, default_W_CITYIDs, 1, config.isMetric);

NewsApiClient newsClient(config.newsApiKey, config.newsSource);
DailyQuoteApiClient dailyQuoteClient(config.quoteUrl);
DailyQuizApiClient dailyQuizClient(config.quizUrl);

long lastEpoch = 0;
long firstEpoch = 0;
long displayOffEpoch = 0;
int displayRefreshCount = 1;
String lastMinute = "xx";

boolean displayOn = true;

bool buttonPressed = false;
bool pinRequested = false;
bool wifiConnected = false;
bool wifiAttempted = false;
unsigned long lastStatusUpdate = 0;

// Task di inizializzazione (WiFi + NTP + fetch dati in background)
volatile bool _initTaskDone = false;
volatile bool _initWiFiSuccess = false;
bool _initTaskCreated = false;
bool _bootInitApplied = false;

void checkDisplay();
void initNtpTime();
bool connectToWiFi();

// Task FreeRTOS: eseguito in background durante il boot display
// Si occupa di WiFi, NTP e fetch iniziale di tutti i dati abilitati
void initTask(void* parameter) {
    if (connectToWiFi()) {
        _initWiFiSuccess = true;
        initNtpTime();

        // Fetch dati iniziali
        weatherAndTime.getWeatherAndTimeData(weatherClient, firstEpoch, lastEpoch);
        if (config.isNews)  news.getNewsData(newsClient);
        if (config.isQuote) dailyQuote.getQuoteData(dailyQuoteClient);
        if (config.isQuiz)  dailyQuiz.getQuizData(dailyQuizClient);

        // Prepara i messaggi per il display (pronti all'avvio)
        PDisplay.dateMessage    = weatherAndTime.getDateText();
        PDisplay.clockMessage   = weatherAndTime.getTimeText();
        if (config.isWeather) PDisplay.weatherMessage = weatherAndTime.getWeatherText(weatherClient);
        if (config.isNews)    PDisplay.newsMessage    = news.getNewsText(newsClient);
        if (config.isQuote)   PDisplay.quoteMessage   = dailyQuote.getQuoteText(dailyQuoteClient);
        if (config.isQuiz)    PDisplay.quizMessage    = dailyQuiz.getQuizText(dailyQuizClient);
        if (config.isBrand)   PDisplay.brandMessage   = config.brandText;
    }
    _initTaskDone = true;
    vTaskDelete(NULL);
}

void initNtpTime() {
    Serial.println("Configuring NTP with POSIX timezone: " + config.TIMEZONE);
    configTzTime(config.TIMEZONE.c_str(), "pool.ntp.org", "time.cloudflare.com", "time.google.com");

    // Wait for NTP sync (up to 30 seconds)
    Serial.print("Waiting for NTP sync");
    int attempts = 0;
    while (time(nullptr) < 100000 && attempts < 60) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    Serial.println();

    if (time(nullptr) > 100000) {
        time_t utc = time(nullptr);
        struct tm *local_tm = localtime(&utc);
        setTime(local_tm->tm_hour, local_tm->tm_min, local_tm->tm_sec,
                local_tm->tm_mday, local_tm->tm_mon + 1, local_tm->tm_year + 1900);
        Serial.println("NTP time synced successfully");
    } else {
        Serial.println("NTP sync failed - time may be incorrect");
    }
}

bool connectToWiFi() {
    if (strlen(config.WIFI_SSID) == 0) {
        Serial.println("No WiFi SSID configured - waiting for BLE config");
        return false;
    }

    Serial.println("Connecting to WiFi: " + String(config.WIFI_SSID));
    WiFi.mode(WIFI_STA);
    WiFi.begin(config.WIFI_SSID, config.WIFI_PASSWORD);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("Connected! IP: " + WiFi.localIP().toString());
        return true;
    }

    Serial.println("WiFi connection failed - stopping auto-reconnect");
    WiFi.disconnect(false);  // stop driver auto-reconnect, keep credentials
    return false;
}

void setup()
{
    // Start Terminal Debug
    Debug.begin();

    // Start Memory Settings
    initConfigurations();
    loadConfigurations();
    if (!setLanguage(config.lang)) {
        Serial.println("Unknown language '" + config.lang + "', using default");
        config.lang = default_LANGUAGE;
    }

    // Set services based on memory configuration
    weatherClient.setApiKey(config.WAPIKEY);
    weatherClient.setCityIDs(String(config.CityID));
    newsClient.setNewsApi(config.newsApiKey);
    newsClient.setNewsSource(config.newsSource);
    dailyQuoteClient.setQuoteSource(config.quoteUrl);
    dailyQuizClient.setQuizSource(config.quizUrl);

    // Start Matrix Display
    PDisplay.begin(P);

    #ifdef ENABLE_SOUND
        // Starting sound
        buzzerInit(BUZZER_PIN);
        delay(500);
        buzzerPlay(S_HAPPY);
    #endif

    // Initialize physical button
    buttonSetup();

    // Initialize WiFi radio before BLE for proper coexistence
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    // Initialize BLE server (always running for config)
    bleConfigInit();

    #ifdef ENABLE_MELODY
        melodyPlayerInit();
    #endif

    PDisplay.wifiConfigured = (strlen(config.WIFI_SSID) > 0);
    // Show BLE PIN on display for pairing
    PDisplay.blePinMessage = String(bleGetPinCode());
}
void loop() {
    // Avvia il task di inizializzazione una sola volta (in background durante il boot display)
    if (!_initTaskCreated) {
        _initTaskCreated = true;
        if (strlen(config.WIFI_SSID) > 0) {
            xTaskCreatePinnedToCore(initTask, "initTask", 16384, NULL, 1, NULL, 0);
        } else {
            _initTaskDone = true; // Nessun WiFi configurato: salta l'attesa
        }
    }

    if (PDisplay.displayBooted == false){
        // Segnala al display boot loop che l'init è completato
        if (_initTaskDone && !PDisplay.initDone) {
            PDisplay.initDone = true;
        }
        PDisplay.displayBootLoop(P);
    }
    else
    {
        // Applica i risultati del task di init (una sola volta dopo il boot)
        if (!_bootInitApplied) {
            _bootInitApplied = true;
            wifiAttempted = true;
            wifiConnected = _initWiFiSuccess;
            if (wifiConnected) {
                PDisplay.wifiConfigured = true;
                PDisplay.displayMode = 1;
                displayRefreshCount = config.minutesScroll;
                #ifdef ENABLE_SOUND
                if (connectionSound == false) {
                    if (!melodyPlayerIsActive()) buzzerPlay(S_CONNECTION);
                    connectionSound = true;
                }
                #endif
            }
            bleUpdateStatus();
        }

        // Riconnessione WiFi dopo trigger BLE (bloccante, evento raro)
        if (!wifiConnected && !wifiAttempted && strlen(config.WIFI_SSID) > 0) {
            wifiAttempted = true;
            if (connectToWiFi()) {
                wifiConnected = true;
                initNtpTime();
                PDisplay.wifiConfigured = true;
                PDisplay.displayMode = 1;
                displayRefreshCount = config.minutesScroll;
                #ifdef ENABLE_SOUND
                if (connectionSound == false) {
                    if (!melodyPlayerIsActive()) buzzerPlay(S_CONNECTION);
                    connectionSound = true;
                }
                #endif
            }
            bleUpdateStatus();
        }

        // Check if BLE triggered a WiFi reconnect
        if (bleConfigNeedsReconnect()) {
            bleConfigClearReconnect();
            wifiConnected = false;
            wifiAttempted = false;
            WiFi.disconnect();
            PDisplay.wifiConfigured = (strlen(config.WIFI_SSID) > 0);
            Serial.println("BLE triggered WiFi reconnect");
        }

        // Check if BLE triggered a WiFi scan
        if (bleConfigNeedsScan()) {
            bleConfigClearScan();
            performWiFiScan();
        }

        // Check if BLE triggered a timezone update
        if (bleConfigNeedsTimezoneUpdate()) {
            bleConfigClearTimezoneUpdate();
            Serial.println("Applying new timezone: " + config.TIMEZONE);
            configTzTime(config.TIMEZONE.c_str(), "pool.ntp.org", "time.cloudflare.com", "time.google.com");
            delay(100);
            time_t utc = time(nullptr);
            struct tm *local_tm = localtime(&utc);
            setTime(local_tm->tm_hour, local_tm->tm_min, local_tm->tm_sec,
                    local_tm->tm_mday, local_tm->tm_mon + 1, local_tm->tm_year + 1900);
        }

        // OTA aggiornamento firmware via BLE
        if (bleConfigNeedsOTAUpdate()) {
            bleConfigClearOTAUpdate();
            if (wifiConnected) {
                checkAndUpdateFirmware(P);
            }
        }

        // Applicazione immediata dei settings generali (moduli e autoscroll) via BLE
        if (bleConfigNeedsGeneralUpdate()) {
            bleConfigClearGeneralUpdate();
            displayRefreshCount = config.minutesScroll;
            // Torna al clock e riparti con i nuovi settings
            PDisplay.displayMode = 1;
            PDisplay.enableClockMode = true;
            P.displayReset(0);
            Serial.println("General settings applied immediately");
        }

        // Cambio lingua del display: le stringhe cambiano subito, i dati
        // tradotti dai servizi (meteo, frase, indovinello) vengono riscaricati
        if (bleConfigNeedsLanguageUpdate()) {
            bleConfigClearLanguageUpdate();
            setLanguage(config.lang);
            lastEpoch = 0;  // forza il refresh dei dati al prossimo ciclo
            Serial.println("Display language set to: " + config.lang);
        }

        // Preview immediato del brand message aggiornato via BLE
        if (bleConfigNeedsBrandPreview()) {
            bleConfigClearBrandPreview();
            PDisplay.brandMessage = config.brandText;
            PDisplay.displayMode = 7;
            P.displayReset(0);
            #ifdef ENABLE_SOUND
            if (!melodyPlayerIsActive()) buzzerPlay(S_HAPPY);
            #endif
        }

        // Melody play trigger via BLE
        #ifdef ENABLE_MELODY
        if (bleConfigNeedsMelodyPlay()) {
            MelodyRequest req = bleConfigGetMelody();
            bleConfigClearMelodyPlay();
            xQueueOverwrite(_melodyQueue, &req);
        }
        #endif

        // Periodically update BLE status (every 10 seconds)
        if (millis() - lastStatusUpdate > 10000) {
            lastStatusUpdate = millis();
            bleUpdateStatus();
        }

        // Handle physical button (always, even without WiFi)
        buttonLoop(buttonPressed, pinRequested);
        if (pinRequested) {
            PDisplay.showPinRequested = true;
            PDisplay.blePinMessage = String(bleGetPinCode());
            pinRequested = false;
        }

        if (wifiConnected)
        {
            checkDisplay(); // this will see if we need to turn it on or off for night mode, after Main Loop

            if (displayOn){

                if ((getMinutesFromLastRefresh(lastEpoch) >= config.refreshRate) || lastEpoch == 0) {
                    // Weather and Time from API
                    weatherAndTime.getWeatherAndTimeData(weatherClient, firstEpoch, lastEpoch);
                    if (config.isNews){
                        news.getNewsData(newsClient);
                    }
                    if (config.isQuote){
                        dailyQuote.getQuoteData(dailyQuoteClient);
                    }
                    if (config.isQuiz){
                        dailyQuiz.getQuizData(dailyQuizClient);
                    }
                }

                if (lastMinute != TimeFormat::zeroPad(minute())) {
                    lastMinute = TimeFormat::zeroPad(minute());
                    // Risincronizza TimeLib dal clock di sistema ogni minuto (gestisce cambio ora legale/solare)
                    {
                        time_t utc = time(nullptr);
                        struct tm *local_tm = localtime(&utc);
                        setTime(local_tm->tm_hour, local_tm->tm_min, local_tm->tm_sec,
                                local_tm->tm_mday, local_tm->tm_mon + 1, local_tm->tm_year + 1900);
                    }
                    displayRefreshCount --;
                    // Check to see if we need to Scroll some Data
                    if (displayRefreshCount <= 0) {
                        displayRefreshCount = config.minutesScroll;
                        PDisplay.dateMessage = weatherAndTime.getDateText();
                        PDisplay.weatherMessage = weatherAndTime.getWeatherText(weatherClient);
                        if (config.isNews){
                            PDisplay.newsMessage = news.getNewsText(newsClient);
                        }
                        if (config.isQuote){
                            PDisplay.quoteMessage = dailyQuote.getQuoteText(dailyQuoteClient);
                        }
                        if (config.isQuiz){
                            #ifdef ENABLE_SOUND
                                // Play a sound if soluzion Revealed
                                int currentHour = hour();
                                if (currentHour >= config.quizHour){
                                    if (solutionSound == false){
                                        if (!melodyPlayerIsActive()) buzzerPlay(S_SURPRISE);
                                        solutionSound = true;
                                    }
                                }else{
                                    solutionSound = false;
                                }
                            #endif
                            PDisplay.quizMessage =  dailyQuiz.getQuizText(dailyQuizClient);
                        }
                        if (config.isBrand){
                            PDisplay.brandMessage = config.brandText;
                        }
                        if (config.isClockAS) {
                            PDisplay.disableClockMode = true;
                        }
                    }
                }

                PDisplay.clockMessage = weatherAndTime.getTimeText();

            }
            PDisplay.displayLoop(P, buttonPressed);
        } else {
            // Senza WiFi: mostra solo il messaggio di connessione (BLE PIN)
            if (PDisplay.displayMode != 10) {
                PDisplay.displayMode = 10;
                P.displayReset(0);
            }
            PDisplay.displayLoop(P, buttonPressed);
        }

    }

}

// Toggle on and off the display if user defined times
void checkDisplay() {
  if (config.dTurnOn == "" || config.dTurnOff == "") {
    return; // nothing to do
  }

  String currentTime = TimeFormat::zeroPad(hour()) + ":" + TimeFormat::zeroPad(minute());

  if (currentTime == config.dTurnOn && !displayOn) {
    Debug.println("Time to turn display on: " + currentTime);
    displayOn = true;
    if (getMinutesFromLastRefresh(displayOffEpoch) >= config.refreshRate) {
      // The display has been off longer than the minutes between refresh -- need to get fresh data
      lastEpoch = 0; // this should force a data pull of the weather
      displayOffEpoch = 0;  // reset
    }
    // MD PAROLA Display: resume
    P.displayShutdown(false);
  }

  if (currentTime == config.dTurnOff && displayOn) {
    Debug.println("Time to turn display off: " + currentTime);
    displayOn = false;
    displayOffEpoch = lastEpoch;
    // MD PAROLA Display: shutdown display hardware
    P.displayShutdown(true);
  }
}
