#ifndef OTA_HELPER_H
#define OTA_HELPER_H

#include <Arduino.h>
#include <EasyOTA.h>
#include <MD_Parola.h>
#include <WiFiClientSecure.h>
#include "../Settings.h"

#ifndef DEVICE_TYPE
#define DEVICE_TYPE "esp32dev"
#endif

void checkAndUpdateFirmware(MD_Parola &P) {
    // Mostra "Update" sul display prima del blocco OTA
    P.setFont(0, nullptr);
    P.displayText("Update", PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
    P.displayAnimate();

    String versionEndpoint  = "/api/fw/ver?device=" + String(DEVICE_TYPE);
    String firmwareEndpoint = "/api/fw/dl?device="  + String(DEVICE_TYPE);

    OTAConfig configOTA(
        String(FIRMWARE_CODE),
        default_DAILY_QUOTE_URL,
        versionEndpoint,
        firmwareEndpoint,
        true
    );

    WiFiClientSecure *clientOTA = new WiFiClientSecure;
    if (clientOTA) {
        clientOTA->setInsecure();
        EasyOTA ota(configOTA);
        ota.runUpdateRoutine(clientOTA);
        delete clientOTA;
    }
}

#endif
