/*
   __                    _            _
  / _|                  | |          | |
 | |_ _ __ ___  ___  ___| | ___   ___| | __
 |  _| '__/ _ \/ _ \/ __| |/ _ \ / __| |/ /
 | | | | |  __/  __/ (__| | (_) | (__|   <
 |_| |_|  \___|\___|\___|_|\___/ \___|_|\_\

                                           - BLEConfig
*/

#pragma once

#include <NimBLEDevice.h>
#include <ArduinoJson.h>
#include <TimeLib.h>
#include <WiFi.h>
#include <vector>
#include <esp_mac.h>
#include "FileMemorySettings.h"
#include "../Settings.h"
#include "translations/lang.h"

// Service UUID
#define BLE_SERVICE_UUID          "FC000001-1234-5678-9ABC-DEFF0EEC10C0"

// Characteristic UUIDs
#define CHAR_WIFI_UUID            "FC000010-1234-5678-9ABC-DEFF0EEC10C0"
#define CHAR_WIFI_SCAN_UUID       "FC000011-1234-5678-9ABC-DEFF0EEC10C0"
#define CHAR_GENERAL_UUID         "FC000020-1234-5678-9ABC-DEFF0EEC10C0"
#define CHAR_TIMEWEATHER_UUID     "FC000030-1234-5678-9ABC-DEFF0EEC10C0"
#define CHAR_NEWS_UUID            "FC000040-1234-5678-9ABC-DEFF0EEC10C0"
#define CHAR_BRAND_UUID           "FC000050-1234-5678-9ABC-DEFF0EEC10C0"
#define CHAR_QUOTEQUIZ_UUID       "FC000060-1234-5678-9ABC-DEFF0EEC10C0"
#define CHAR_DISPLAY_UUID         "FC000070-1234-5678-9ABC-DEFF0EEC10C0"
#define CHAR_STATUS_UUID          "FC000090-1234-5678-9ABC-DEFF0EEC10C0"
#define CHAR_COMMAND_UUID         "FC0000A0-1234-5678-9ABC-DEFF0EEC10C0"
#define CHAR_AUTH_UUID            "FC0000B0-1234-5678-9ABC-DEFF0EEC10C0"
#ifdef ENABLE_MELODY
#define CHAR_MELODY_UUID          "FC0000C0-1234-5678-9ABC-DEFF0EEC10C0"
#include "workers/MelodyPlayer.h"
#define MELODY_PAGE_SIZE          10
static int8_t _melodyListPage = -1;   // -1 = legacy full list (old apps); set by {"page":n}
#endif
#ifdef ENABLE_ALARMS
#define CHAR_ALARM_UUID           "FC0000D0-1234-5678-9ABC-DEFF0EEC10C0"
#include "workers/AlarmManager.h"
static uint8_t _alarmReadCursor = 0;  // k-th alarm returned by the next read; set by {"get":k}
#endif

// State flags
static bool _bleNeedsReconnect = false;
static bool _bleNeedsScan = false;
static uint16_t _bleMtu = 23;  // MTU negoziato con il client connesso
static bool _bleNeedsTimezoneUpdate = false;
static bool _bleNeedsOTAUpdate = false;
static bool _bleNeedsBrandPreview = false;
static bool _bleNeedsGeneralUpdate = false;
static bool _bleNeedsLanguageUpdate = false;
#ifdef ENABLE_MELODY
static volatile bool _bleNeedsMelodyPlay = false;
static MelodyRequest _pendingMelodyRequest = {};
#endif
static bool _authenticated = false;
static uint32_t _blePinCode = 0;

// Characteristic pointers for notify
static NimBLECharacteristic* statusChar = nullptr;
static NimBLECharacteristic* wifiScanChar = nullptr;

bool bleConfigNeedsReconnect() { return _bleNeedsReconnect; }
void bleConfigClearReconnect() { _bleNeedsReconnect = false; }
bool bleConfigNeedsScan() { return _bleNeedsScan; }
void bleConfigClearScan() { _bleNeedsScan = false; }
bool bleConfigNeedsTimezoneUpdate() { return _bleNeedsTimezoneUpdate; }
void bleConfigClearTimezoneUpdate() { _bleNeedsTimezoneUpdate = false; }
bool bleConfigNeedsOTAUpdate() { return _bleNeedsOTAUpdate; }
void bleConfigClearOTAUpdate() { _bleNeedsOTAUpdate = false; }
bool bleConfigNeedsBrandPreview() { return _bleNeedsBrandPreview; }
void bleConfigClearBrandPreview() { _bleNeedsBrandPreview = false; }
bool bleConfigNeedsGeneralUpdate() { return _bleNeedsGeneralUpdate; }
void bleConfigClearGeneralUpdate() { _bleNeedsGeneralUpdate = false; }
bool bleConfigNeedsLanguageUpdate() { return _bleNeedsLanguageUpdate; }
void bleConfigClearLanguageUpdate() { _bleNeedsLanguageUpdate = false; }
#ifdef ENABLE_MELODY
bool bleConfigNeedsMelodyPlay()    { return _bleNeedsMelodyPlay; }
void bleConfigClearMelodyPlay()    { _bleNeedsMelodyPlay = false; }
MelodyRequest bleConfigGetMelody() { return _pendingMelodyRequest; }
#endif
uint32_t bleGetPinCode() { return _blePinCode; }

// ==================== Encryption type helper ====================

String getEncryptionType(wifi_auth_mode_t authMode) {
    switch (authMode) {
        case WIFI_AUTH_OPEN:            return "OPEN";
        case WIFI_AUTH_WEP:             return "WEP";
        case WIFI_AUTH_WPA_PSK:         return "WPA";
        case WIFI_AUTH_WPA2_PSK:        return "WPA2";
        case WIFI_AUTH_WPA_WPA2_PSK:    return "WPA_WPA2";
        case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2_ENT";
        case WIFI_AUTH_WPA3_PSK:        return "WPA3";
        default:                        return "UNKNOWN";
    }
}

// ==================== WiFi Scan ====================

// Protocollo risultati (caratteristica WIFI_SCAN, via notify):
//   {"n":[{"s":ssid,"r":rssi,"e":enc},...],"i":<blocco>,"c":<totale blocchi>}
// Ogni blocco sta in una notifica (MTU-3 byte). I blocchi vengono inviati in
// ordine inverso (c-1 ... 0): il blocco 0, con le reti più forti, arriva per
// ultimo, così le app che non conoscono "i"/"c" mostrano comunque le migliori.

#define WIFI_SCAN_MAX_NETWORKS 40

struct ScannedNetwork {
    String ssid;
    int32_t rssi;
    String enc;
};

void performWiFiScan() {
    if (wifiScanChar == nullptr) return;

    WiFi.disconnect(false);  // ensure driver is not busy connecting
    delay(100);
    int n = WiFi.scanNetworks(false, false);
    if (n < 0) {
        Serial.println("BLE: WiFi scan failed (" + String(n) + ")");
        n = 0;
    }

    // Reti ordinate per RSSI (ordine del driver): niente nascoste né SSID duplicati
    std::vector<ScannedNetwork> found;
    for (int i = 0; i < n && found.size() < WIFI_SCAN_MAX_NETWORKS; i++) {
        String ssid = WiFi.SSID(i);
        if (ssid.length() == 0) continue;
        bool dup = false;
        for (const auto& f : found) {
            if (f.ssid == ssid) { dup = true; break; }
        }
        if (dup) continue;
        found.push_back({ssid, WiFi.RSSI(i), getEncryptionType(WiFi.encryptionType(i))});
    }
    WiFi.scanDelete();

    size_t budget = (_bleMtu > 3 ? _bleMtu - 3 : 20);
    if (budget > 512) budget = 512;  // limite massimo di un attributo BLE

    // Suddivisione in blocchi che stanno ciascuno in una notifica
    std::vector<String> chunks;
    JsonDocument doc;
    size_t idx = 0;
    while (true) {
        doc.clear();
        JsonArray arr = doc["n"].to<JsonArray>();
        doc["i"] = 99;  // segnaposto a due cifre per misurare la dimensione finale
        doc["c"] = 99;
        while (idx < found.size()) {
            JsonObject net = arr.add<JsonObject>();
            net["s"] = found[idx].ssid;
            net["r"] = found[idx].rssi;
            net["e"] = found[idx].enc;
            if (measureJson(doc) > budget) {
                arr.remove(arr.size() - 1);
                if (arr.size() == 0) idx++;  // da sola non entra (MTU minimo): si scarta
                break;
            }
            idx++;
        }
        if (arr.size() > 0) {
            String part;
            serializeJson(arr, part);
            chunks.push_back(part);
        }
        if (idx >= found.size() || chunks.size() >= 99) break;
    }
    if (chunks.empty()) chunks.push_back("[]");

    int total = chunks.size();
    for (int c = total - 1; c >= 0; c--) {
        String json = "{\"n\":" + chunks[c] + ",\"i\":" + String(c) + ",\"c\":" + String(total) + "}";
        wifiScanChar->setValue(json.c_str());
        wifiScanChar->notify();
        if (c > 0) delay(30);  // lascia svuotare i buffer dello stack BLE
    }

    Serial.println("BLE: WiFi scan complete, found " + String(n) + " networks, sent " +
                   String(found.size()) + " in " + String(total) + " chunks (max " +
                   String(budget) + " bytes)");
}

// ==================== Callback Classes ====================

// --- Auth (PIN verification - app-level authentication) ---
class AuthCallbacks : public NimBLECharacteristicCallbacks {
    void onRead(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        JsonDocument doc;
        doc["auth"] = _authenticated;
        String json;
        serializeJson(doc, json);
        pChar->setValue(json.c_str());
    }

    void onWrite(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        std::string val = pChar->getValue();
        JsonDocument doc;
        if (deserializeJson(doc, val.c_str())) return;

        uint32_t pin = doc["pin"] | 0;
        if (pin == _blePinCode && pin != 0) {
            _authenticated = true;
            Serial.println("BLE: PIN verified - authenticated");
        } else {
            _authenticated = false;
            Serial.println("BLE: PIN rejected");
        }

        JsonDocument resp;
        resp["auth"] = _authenticated;
        String json;
        serializeJson(resp, json);
        pChar->setValue(json.c_str());
    }
};

// --- WiFi Config ---
class WiFiConfigCallbacks : public NimBLECharacteristicCallbacks {
    void onRead(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) { pChar->setValue("{\"err\":\"auth\"}"); return; }
        JsonDocument doc;
        doc["ssid"] = config.WIFI_SSID;
        doc["pass"] = "********";

        String json;
        serializeJson(doc, json);
        pChar->setValue(json.c_str());
    }

    void onWrite(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) return;
        std::string val = pChar->getValue();
        JsonDocument doc;
        if (deserializeJson(doc, val.c_str())) return;

        if (!doc["ssid"].isNull())
            strlcpy(config.WIFI_SSID, doc["ssid"] | "", sizeof(config.WIFI_SSID));
        if (!doc["pass"].isNull())
            strlcpy(config.WIFI_PASSWORD, doc["pass"] | "", sizeof(config.WIFI_PASSWORD));

        writeConfigurations();
        _bleNeedsReconnect = true;
        Serial.println("BLE: WiFi config updated, will reconnect");
    }
};

// --- General Toggles ---
class GeneralCallbacks : public NimBLECharacteristicCallbacks {
    void onRead(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) { pChar->setValue("{\"err\":\"auth\"}"); return; }
        JsonDocument doc;
        doc["clk"] = config.isClock;
        doc["clkAS"] = config.isClockAS;
        doc["cal"] = config.isCalendar;
        doc["calAS"] = config.isCalAS;
        doc["wea"] = config.isWeather;
        doc["weaAS"] = config.isWeaAS;
        doc["news"] = config.isNews;
        doc["newsAS"] = config.isNewsAS;
        doc["brand"] = config.isBrand;
        doc["brandAS"] = config.isBrandAS;
        doc["quote"] = config.isQuote;
        doc["quoteAS"] = config.isQuoteAS;
        doc["quiz"] = config.isQuiz;
        doc["quizAS"] = config.isQuizAS;
        doc["refresh"] = config.refreshRate;
        doc["lang"] = config.lang;

        String json;
        serializeJson(doc, json);
        pChar->setValue(json.c_str());
    }

    void onWrite(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) return;
        std::string val = pChar->getValue();
        JsonDocument doc;
        if (deserializeJson(doc, val.c_str())) return;

        if (!doc["clk"].isNull()) config.isClock = doc["clk"];
        if (!doc["clkAS"].isNull()) config.isClockAS = doc["clkAS"];
        if (!doc["cal"].isNull()) config.isCalendar = doc["cal"];
        if (!doc["calAS"].isNull()) config.isCalAS = doc["calAS"];
        if (!doc["wea"].isNull()) config.isWeather = doc["wea"];
        if (!doc["weaAS"].isNull()) config.isWeaAS = doc["weaAS"];
        if (!doc["news"].isNull()) config.isNews = doc["news"];
        if (!doc["newsAS"].isNull()) config.isNewsAS = doc["newsAS"];
        if (!doc["brand"].isNull()) config.isBrand = doc["brand"];
        if (!doc["brandAS"].isNull()) config.isBrandAS = doc["brandAS"];
        if (!doc["quote"].isNull()) config.isQuote = doc["quote"];
        if (!doc["quoteAS"].isNull()) config.isQuoteAS = doc["quoteAS"];
        if (!doc["quiz"].isNull()) config.isQuiz = doc["quiz"];
        if (!doc["quizAS"].isNull()) config.isQuizAS = doc["quizAS"];
        if (!doc["refresh"].isNull()) config.refreshRate = doc["refresh"];
        if (!doc["lang"].isNull()) {
            String lang = doc["lang"].as<String>();
            lang.toLowerCase();
            if (isSupportedLanguage(lang) && lang != config.lang) {
                config.lang = lang;
                _bleNeedsLanguageUpdate = true;
            }
        }

        writeConfigurations();
        _bleNeedsGeneralUpdate = true;
        Serial.println("BLE: General settings updated");
    }
};

// --- Time & Weather ---
class TimeWeatherCallbacks : public NimBLECharacteristicCallbacks {
    void onRead(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) { pChar->setValue("{\"err\":\"auth\"}"); return; }
        JsonDocument doc;
        doc["tz"] = config.TIMEZONE;
        doc["h24"] = config.is24hour;
        doc["pm"] = config.isPM;
        doc["flash"] = config.isFlash;
        doc["wKey"] = config.WAPIKEY;
        doc["city"] = config.CityID;
        doc["sCity"] = config.SHOW_CITY;
        doc["sCond"] = config.SHOW_CONDITION;
        doc["sHum"] = config.SHOW_HUMIDITY;
        doc["sWind"] = config.SHOW_WIND;
        doc["sWDir"] = config.SHOW_WINDDIR;
        doc["sPress"] = config.SHOW_PRESSURE;
        doc["sHL"] = config.SHOW_HIGHLOW;
        doc["metric"] = config.isMetric;

        String json;
        serializeJson(doc, json);
        pChar->setValue(json.c_str());
    }

    void onWrite(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) return;
        std::string val = pChar->getValue();
        JsonDocument doc;
        if (deserializeJson(doc, val.c_str())) return;

        if (!doc["tz"].isNull()) {
            config.TIMEZONE = doc["tz"].as<String>();
            _bleNeedsTimezoneUpdate = true;
            Serial.println("BLE: Timezone changed to: " + config.TIMEZONE);
        }
        if (!doc["h24"].isNull()) config.is24hour = doc["h24"];
        if (!doc["pm"].isNull()) config.isPM = doc["pm"];
        if (!doc["flash"].isNull()) config.isFlash = doc["flash"];
        if (!doc["wKey"].isNull()) config.WAPIKEY = doc["wKey"].as<String>();
        if (!doc["city"].isNull()) config.CityID = doc["city"];
        if (!doc["sCity"].isNull()) config.SHOW_CITY = doc["sCity"];
        if (!doc["sCond"].isNull()) config.SHOW_CONDITION = doc["sCond"];
        if (!doc["sHum"].isNull()) config.SHOW_HUMIDITY = doc["sHum"];
        if (!doc["sWind"].isNull()) config.SHOW_WIND = doc["sWind"];
        if (!doc["sWDir"].isNull()) config.SHOW_WINDDIR = doc["sWDir"];
        if (!doc["sPress"].isNull()) config.SHOW_PRESSURE = doc["sPress"];
        if (!doc["sHL"].isNull()) config.SHOW_HIGHLOW = doc["sHL"];
        if (!doc["metric"].isNull()) config.isMetric = doc["metric"];

        writeConfigurations();
        Serial.println("BLE: Time/Weather settings updated");
    }
};

// --- News ---
class NewsCallbacks : public NimBLECharacteristicCallbacks {
    void onRead(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) { pChar->setValue("{\"err\":\"auth\"}"); return; }
        JsonDocument doc;
        doc["key"] = config.newsApiKey;
        doc["src"] = config.newsSource;

        String json;
        serializeJson(doc, json);
        pChar->setValue(json.c_str());
    }

    void onWrite(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) return;
        std::string val = pChar->getValue();
        JsonDocument doc;
        if (deserializeJson(doc, val.c_str())) return;

        if (!doc["key"].isNull()) config.newsApiKey = doc["key"].as<String>();
        if (!doc["src"].isNull()) config.newsSource = doc["src"].as<String>();

        writeConfigurations();
        Serial.println("BLE: News settings updated");
    }
};

// --- Brand ---
class BrandCallbacks : public NimBLECharacteristicCallbacks {
    void onRead(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) { pChar->setValue("{\"err\":\"auth\"}"); return; }
        JsonDocument doc;
        doc["text"] = config.brandText;

        String json;
        serializeJson(doc, json);
        pChar->setValue(json.c_str());
    }

    void onWrite(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) return;
        std::string val = pChar->getValue();
        JsonDocument doc;
        if (deserializeJson(doc, val.c_str())) return;

        if (!doc["text"].isNull()) config.brandText = doc["text"].as<String>();

        writeConfigurations();
        _bleNeedsBrandPreview = true;
        Serial.println("BLE: Brand settings updated");
    }
};

// --- Quote & Quiz ---
class QuoteQuizCallbacks : public NimBLECharacteristicCallbacks {
    void onRead(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) { pChar->setValue("{\"err\":\"auth\"}"); return; }
        JsonDocument doc;
        doc["quoteUrl"] = config.quoteUrl;
        doc["quizUrl"] = config.quizUrl;
        doc["quizHour"] = config.quizHour;

        String json;
        serializeJson(doc, json);
        pChar->setValue(json.c_str());
    }

    void onWrite(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) return;
        std::string val = pChar->getValue();
        JsonDocument doc;
        if (deserializeJson(doc, val.c_str())) return;

        if (!doc["quoteUrl"].isNull()) config.quoteUrl = doc["quoteUrl"].as<String>();
        if (!doc["quizUrl"].isNull()) config.quizUrl = doc["quizUrl"].as<String>();
        if (!doc["quizHour"].isNull()) config.quizHour = doc["quizHour"];

        writeConfigurations();
        Serial.println("BLE: Quote/Quiz settings updated");
    }
};

// --- Display ---
class DisplayCallbacks : public NimBLECharacteristicCallbacks {
    void onRead(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) { pChar->setValue("{\"err\":\"auth\"}"); return; }
        JsonDocument doc;
        doc["bright"] = config.ledIntensity;
        doc["speed"] = config.ledDisplayTime;
        doc["scroll"] = config.minutesScroll;
        doc["on"] = config.dTurnOn;
        doc["off"] = config.dTurnOff;
        String json;
        serializeJson(doc, json);
        pChar->setValue(json.c_str());
    }

    void onWrite(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) return;
        std::string val = pChar->getValue();
        JsonDocument doc;
        if (deserializeJson(doc, val.c_str())) return;

        if (!doc["bright"].isNull()) config.ledIntensity = doc["bright"];
        if (!doc["speed"].isNull()) config.ledDisplayTime = doc["speed"];
        if (!doc["scroll"].isNull()) config.minutesScroll = doc["scroll"];
        if (!doc["on"].isNull()) config.dTurnOn = doc["on"].as<String>();
        if (!doc["off"].isNull()) config.dTurnOff = doc["off"].as<String>();
        writeConfigurations();
        Serial.println("BLE: Display settings updated");
    }
};


// --- Command ---
class CommandCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) return;
        std::string val = pChar->getValue();
        JsonDocument doc;
        if (deserializeJson(doc, val.c_str())) return;

        String cmd = doc["cmd"] | "";
        Serial.println("BLE: Command received: " + cmd);

        if (cmd == "save") {
            writeConfigurations();
        } else if (cmd == "reboot") {
            writeConfigurations();
            delay(500);
            ESP.restart();
        } else if (cmd == "factory_reset") {
            SPIFFS.remove("/settings.json");
            delay(500);
            ESP.restart();
        } else if (cmd == "wifi_reconnect") {
            _bleNeedsReconnect = true;
        } else if (cmd == "wifi_scan") {
            _bleNeedsScan = true;
        } else if (cmd == "ota_update") {
            _bleNeedsOTAUpdate = true;
        }
    }
};

// ==================== Status Update ====================

void bleUpdateStatus() {
    if (statusChar == nullptr) return;

    JsonDocument doc;
    doc["fw"]         = FIRMWARE_VERSION;
    doc["fwCode"]     = FIRMWARE_CODE;
    doc["serverUrl"]  = config.quoteUrl;
    doc["deviceType"] = DEVICE_TYPE;
    doc["wifi"] = (WiFi.status() == WL_CONNECTED);
    doc["ip"] = WiFi.localIP().toString();
    doc["heap"] = ESP.getFreeHeap();
    doc["ssid"] = config.WIFI_SSID;
    doc["timeOk"] = (year() >= 2024);  // clock synced: alarms can ring
    #ifdef ENABLE_MELODY
    doc["melodyPage"] = MELODY_PAGE_SIZE;  // melody list readable in pages ({"page":n})
    #endif
    #ifdef ENABLE_ALARMS
    doc["alarmMax"] = ALARM_MAX;       // feature flag for the app
    #endif

    String json;
    serializeJson(doc, json);
    statusChar->setValue(json.c_str());
    statusChar->notify();
}

// ==================== Melody Callbacks ====================

#ifdef ENABLE_MELODY
class MelodyCallbacks : public NimBLECharacteristicCallbacks {
    // READ → JSON list: {"m":[{"i":0,"n":"Asa Branca"},...]}
    // The full list exceeds the 512-byte BLE attribute limit: new apps write {"page":n}
    // first and get {"m":[...],"p":n,"pc":pages}. Without it the legacy full list is
    // returned (truncated), so old apps keep using their built-in list.
    void onRead(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) {
            pChar->setValue("{\"err\":\"auth\"}");
            return;
        }
        JsonDocument doc;
        JsonArray arr = doc["m"].to<JsonArray>();
        uint8_t from = 0, to = MELODY_COUNT;
        if (_melodyListPage >= 0) {
            from = _melodyListPage * MELODY_PAGE_SIZE;
            to = min<uint16_t>(MELODY_COUNT, from + MELODY_PAGE_SIZE);
            doc["p"] = _melodyListPage;
            doc["pc"] = (MELODY_COUNT + MELODY_PAGE_SIZE - 1) / MELODY_PAGE_SIZE;
        }
        for (uint8_t i = from; i < to; i++) {
            MelodyInfo info;
            memcpy_P(&info, &MELODY_LIST[i], sizeof(MelodyInfo));
            JsonObject o = arr.add<JsonObject>();
            o["i"] = info.id;
            o["n"] = info.name;
        }
        String json;
        serializeJson(doc, json);
        pChar->setValue(json.c_str());
    }

    // WRITE → {"id":5,"msg":"che la forza sia con te!","rep":10}
    void onWrite(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) return;
        std::string val = pChar->getValue();
        JsonDocument doc;
        if (deserializeJson(doc, val.c_str()) != DeserializationError::Ok) return;

        // Select the page returned by the next read
        if (!doc["page"].isNull()) {
            int page = doc["page"] | 0;
            _melodyListPage = (page < 0) ? -1 : page;
            return;
        }

        uint8_t id  = doc["id"]  | 0;
        uint16_t rep = doc["rep"] | 1;
        const char* msg = doc["msg"] | "";

        if (id >= MELODY_COUNT) {
            Serial.println("BLE Melody: invalid id " + String(id));
            return;
        }

        _pendingMelodyRequest.melodyId    = id;
        _pendingMelodyRequest.repeatCount = rep;
        strlcpy(_pendingMelodyRequest.message, msg, sizeof(_pendingMelodyRequest.message));
        _bleNeedsMelodyPlay = true;

        Serial.println("BLE Melody: id=" + String(id) + " rep=" + String(rep) + " msg=" + String(msg));
    }
};
#endif

// ==================== Alarm Callbacks ====================
//   READ  → {"max":10,"n":<count>,"k":<k>,"a":{id,on,h,m,d,mel,snz,msg}}   (a = null if none)
//   WRITE → {"get":k}                     select the k-th alarm for the next read
//           {"set":{"id":-1|id,"on":true,"h":7,"m":30,"d":62,"mel":3,"snz":false,"msg":""}}
//           {"del":id}
//   days "d": bit 0 = Sunday ... bit 6 = Saturday, 0 = once

#ifdef ENABLE_ALARMS
class AlarmCallbacks : public NimBLECharacteristicCallbacks {
    void onRead(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) { pChar->setValue("{\"err\":\"auth\"}"); return; }
        JsonDocument doc;
        doc["max"] = ALARM_MAX;
        doc["n"] = alarmCount();
        doc["k"] = _alarmReadCursor;
        JsonObject a = doc["a"].to<JsonObject>();
        if (!alarmToJson(_alarmReadCursor, a)) doc["a"] = nullptr;
        String json;
        serializeJson(doc, json);
        pChar->setValue(json.c_str());
    }

    void onWrite(NimBLECharacteristic* pChar, NimBLEConnInfo& connInfo) override {
        if (!_authenticated) return;
        std::string val = pChar->getValue();
        JsonDocument doc;
        if (deserializeJson(doc, val.c_str())) return;

        if (!doc["get"].isNull()) {
            _alarmReadCursor = doc["get"] | 0;
        } else if (!doc["set"].isNull()) {
            int id = alarmSet(doc["set"].as<JsonObjectConst>());
            Serial.println("BLE: alarm set -> " + String(id));
        } else if (!doc["del"].isNull()) {
            alarmDelete(doc["del"] | -1);
            Serial.println("BLE: alarm deleted");
        }
    }
};
#endif

// ==================== Server Callbacks ====================

class ServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer* pServer, NimBLEConnInfo& connInfo) override {
        _bleMtu = connInfo.getMTU();
        #ifdef ENABLE_MELODY
        _melodyListPage = -1;
        #endif
        #ifdef ENABLE_ALARMS
        _alarmReadCursor = 0;
        #endif
        Serial.println("BLE: Client connected, MTU " + String(_bleMtu));
    }

    void onMTUChange(uint16_t MTU, NimBLEConnInfo& connInfo) override {
        _bleMtu = MTU;
        Serial.println("BLE: MTU changed to " + String(MTU));
    }

    void onDisconnect(NimBLEServer* pServer, NimBLEConnInfo& connInfo, int reason) override {
        Serial.println("BLE: Client disconnected, restarting advertising");
        _authenticated = false;
        _bleMtu = 23;
        NimBLEDevice::getAdvertising()->start();
    }
};

// ==================== BLE Init ====================

void bleConfigInit() {
    // PIN persistente: genera solo se non presente in config
    if (config.blePinCode == 0) {
        randomSeed(esp_random());
        config.blePinCode = random(100000, 999999);
        writeConfigurations();
        Serial.println("BLE PIN generato: " + String(config.blePinCode));
    } else {
        Serial.println("BLE PIN caricato: " + String(config.blePinCode));
    }
    _blePinCode = config.blePinCode;

    // Generate unique device name from BT MAC address
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_BT);
    snprintf(bleDeviceName, sizeof(bleDeviceName), "FreeClock-%02X%02X", mac[4], mac[5]);

    NimBLEDevice::init(bleDeviceName);
    NimBLEDevice::setMTU(517);
    // Massima potenza TX: con WiFi attivo la coesistenza radio degrada
    // l'advertising e iOS fatica ad agganciare il dispositivo
    NimBLEDevice::setPower(9); // dBm (API NimBLE 2.x)

    // No BLE-level security — authentication is handled at app level via AUTH characteristic

    NimBLEServer* pServer = NimBLEDevice::createServer();
    pServer->setCallbacks(new ServerCallbacks());
    NimBLEService* pService = pServer->createService(BLE_SERVICE_UUID);

    // Auth (PIN verification - app-level)
    NimBLECharacteristic* authChar = pService->createCharacteristic(
        CHAR_AUTH_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE
    );
    authChar->setCallbacks(new AuthCallbacks());

    // WiFi Config
    NimBLECharacteristic* wifiChar = pService->createCharacteristic(
        CHAR_WIFI_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE
    );
    wifiChar->setCallbacks(new WiFiConfigCallbacks());

    // WiFi Scan (read + notify)
    wifiScanChar = pService->createCharacteristic(
        CHAR_WIFI_SCAN_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY
    );

    // General Toggles
    NimBLECharacteristic* generalChar = pService->createCharacteristic(
        CHAR_GENERAL_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE
    );
    generalChar->setCallbacks(new GeneralCallbacks());

    // Time & Weather
    NimBLECharacteristic* twChar = pService->createCharacteristic(
        CHAR_TIMEWEATHER_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE
    );
    twChar->setCallbacks(new TimeWeatherCallbacks());

    // News
    NimBLECharacteristic* newsChar = pService->createCharacteristic(
        CHAR_NEWS_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE
    );
    newsChar->setCallbacks(new NewsCallbacks());

    // Brand
    NimBLECharacteristic* brandChar = pService->createCharacteristic(
        CHAR_BRAND_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE
    );
    brandChar->setCallbacks(new BrandCallbacks());

    // Quote & Quiz
    NimBLECharacteristic* qqChar = pService->createCharacteristic(
        CHAR_QUOTEQUIZ_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE
    );
    qqChar->setCallbacks(new QuoteQuizCallbacks());

    // Display
    NimBLECharacteristic* dispChar = pService->createCharacteristic(
        CHAR_DISPLAY_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE
    );
    dispChar->setCallbacks(new DisplayCallbacks());

    // Status (read + notify) — no auth required
    statusChar = pService->createCharacteristic(
        CHAR_STATUS_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY
    );

    // Command (write only)
    NimBLECharacteristic* cmdChar = pService->createCharacteristic(
        CHAR_COMMAND_UUID,
        NIMBLE_PROPERTY::WRITE
    );
    cmdChar->setCallbacks(new CommandCallbacks());

    // Melody archive (read list + write trigger)
    #ifdef ENABLE_MELODY
    NimBLECharacteristic* melodyChar = pService->createCharacteristic(
        CHAR_MELODY_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE
    );
    melodyChar->setCallbacks(new MelodyCallbacks());
    #endif

    // Alarms (read k-th alarm + write get/set/del)
    #ifdef ENABLE_ALARMS
    NimBLECharacteristic* alarmChar = pService->createCharacteristic(
        CHAR_ALARM_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE
    );
    alarmChar->setCallbacks(new AlarmCallbacks());
    #endif

    pService->start();

    NimBLEAdvertising* pAdvertising = NimBLEDevice::getAdvertising();
    pAdvertising->enableScanResponse(true);
    pAdvertising->addServiceUUID(BLE_SERVICE_UUID);
    pAdvertising->setName(bleDeviceName);
    pAdvertising->setMinInterval(0x20);
    pAdvertising->setMaxInterval(0x40);
    pAdvertising->start();

    Serial.println("BLE Config server started: " + String(bleDeviceName));
}
