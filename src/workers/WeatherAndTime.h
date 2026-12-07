#pragma once

#include <Arduino.h>
#include "Debug.h"
#include "services/OpenWeatherMapClient.h"
#include "services/TimeDB.h"
#include "translations/lang.h"
#include "workers/Utils.h"
#include "workers/FileMemorySettings.h"

class WeatherAndTimeClass {

public:
    uint32_t lastTime = 0;              // Memory (ms)

    void getWeatherAndTimeData(OpenWeatherMapClient &weatherClient, long &firstEpoch, long &lastEpoch){
        // Call Weather API to receive data (solo se abilitato)
        if (config.isWeather) {
            weatherClient.updateWeather();
            if (weatherClient.getError() != "") {
                //TODO: Mostrare l'errore a schermo
                Debug.println(weatherClient.getError());
            }
        }

        // Time is maintained by NTP - sync TimeLib with local time (timezone-aware)
        Debug.println("Syncing time from NTP...");
        time_t utc = time(nullptr);
        if(utc > 5000 || firstEpoch == 0) {
            struct tm *local_tm = localtime(&utc);
            setTime(local_tm->tm_hour, local_tm->tm_min, local_tm->tm_sec,
                    local_tm->tm_mday, local_tm->tm_mon + 1, local_tm->tm_year + 1900);
        } else {
            Debug.println("Time update unsuccessful!");
        }
        lastEpoch = now();
        if (firstEpoch == 0) {
            firstEpoch = now();
            Debug.println("firstEpoch is: " + String(firstEpoch));
        }
    }

    String getDateText(){
        String msg;
        msg += " ";
        msg += TimeFormat::getDayName() + " ";
        msg += String(day()) + " ";
        msg += TimeFormat::getMonthName() + " ";
        msg += String(year()) + "  ";
        return msg;
    }
    String getWeatherText(OpenWeatherMapClient &weatherClient){
        String temperature = weatherClient.getTempRounded(0);
        String description = weatherClient.getDescription(0);
        description.toUpperCase();
        String msg;
        msg += " ";

        if (config.SHOW_CITY) {
            msg += weatherClient.getCity(0) + "  ";
        }
        msg += temperature + getTempSymbol() + "  ";
        if (config.SHOW_HIGHLOW) {
            msg += tr->OPENWEATHER_HIGHLOW + weatherClient.getHigh(0) + "/" + weatherClient.getLow(0) + " " + getTempSymbol() + "  ";
        }
        if (config.SHOW_CONDITION) {
            msg += description + "  ";
        }
        if (config.SHOW_HUMIDITY) {
            msg += tr->OPENWEATHER_HUMIDITY + weatherClient.getHumidityRounded(0) + "%  ";
        }
        if (config.SHOW_WIND) {
            msg += tr->OPENWEATHER_WIND + weatherClient.getDirectionText(0) + " @ " + weatherClient.getWindRounded(0) + " " + getSpeedSymbol() + "  ";
        }
        //line to show barometric pressure
        if (config.SHOW_PRESSURE) {
            msg += tr->OPENWEATHER_PRESSURE + weatherClient.getPressure(0) + getPressureSymbol() + "  ";
        }
        return msg;
    }

    String getTimeText(){
        String msg = hourMinutes();
        if (!config.is24hour && config.isPM) {
            // AM & PM custom font, see:
            // https://github.com/pjrp/MD_MAX72XX-MD_Parola-Font-Editor
            // other fonts:
            // https://github.com/maxbanton/MD_Parola_Fonts
            if (isPM()){
                msg += "M";
            }else{
                msg += "L";
            }
        }
        return msg;
    }
    String hourMinutes() {
        if (config.is24hour) {
            return hour() + secondsIndicator() + TimeFormat::zeroPad(minute());
        } else {
            return hourFormat12() + secondsIndicator() + TimeFormat::zeroPad(minute());
        }
    }
    String secondsIndicator() {
        String rtnValue = ":";
        if (config.isFlash == true && (second() % 2) == 0) {
            rtnValue = " ";
        }
        return rtnValue;
    }
};

WeatherAndTimeClass weatherAndTime;
