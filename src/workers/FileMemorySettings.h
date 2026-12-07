#pragma once

#include "Debug.h"
#include "Settings.h"
#include <ArduinoJson.h>
#include "SPIFFS.h"

// Configuration that we'll store on disk
struct Config {
    boolean isClock;
	boolean isClockAS;
	boolean isCalendar;
	boolean isCalAS;
	boolean isWeather;
	boolean isWeaAS;
	boolean isNews;
	boolean isNewsAS;
	boolean isBrand;
	boolean isBrandAS;
	boolean isQuote;
	boolean isQuoteAS;
	boolean isQuiz;
	boolean isQuizAS;
	int refreshRate;
	String TIMEZONE;
	boolean is24hour;
	boolean isPM;
	boolean isFlash;
	String WAPIKEY;
	int CityID;
	boolean SHOW_CITY;
	boolean SHOW_CONDITION;
	boolean SHOW_HUMIDITY;
	boolean SHOW_WIND;
	boolean SHOW_WINDDIR;
	boolean SHOW_PRESSURE;
	boolean SHOW_HIGHLOW;
	boolean isMetric;
	String newsApiKey;
	String newsSource;
	String brandText;
	String quoteUrl;
	String quizUrl;
	int quizHour;
	int ledIntensity;
	int ledDisplayTime;
	int minutesScroll;
	String dTurnOn;
	String dTurnOff;
	char WIFI_SSID[64];
	char WIFI_PASSWORD[64];
	uint32_t blePinCode;
	String lang;
};

Config config;   

void initConfigurations(){
    // Initialize SPIFFS
	if(!SPIFFS.begin(true)){
		Serial.println("SPIFF (memory): An Error has occurred while mounting SPIFFS");
		return;
	}
    delay(10);
}

void loadConfigurations() {

	File configFile = SPIFFS.open("/settings.json", "r");
	if (!configFile) {
    	Serial.println("- failed to open config file for reading");
    	return;
  	}

  	JsonDocument doc;
	DeserializationError error = deserializeJson(doc, configFile);

  	if (error){
    Serial.println(F("Failed to read file, using default configuration!"));
	}else {
		Serial.println("Loaded configuration from file!");
	}

  	// Copy values from the JsonDocument to the Config
  	config.isClock = doc["isClock"] | default_ENABLE_CLOCK;
	config.isClockAS = doc["isClockAS"] | default_ENABLE_CLOCK_AUTOSCROLL;
	config.isCalendar = doc["isCalendar"] | default_ENABLE_CALENDAR;
	config.isCalAS = doc["isCalAS"] | default_ENABLE_CALENDAR_AUTOSCROLL;
	config.isWeather = doc["isWeather"] | default_ENABLE_WEATHER;
	config.isWeaAS = doc["isWeaAS"] | default_ENABLE_WEATHER_AUTOSCROLL;
	config.isNews = doc["isNews"] | default_ENABLE_NEWS;
	config.isNewsAS = doc["isNewsAS"] | default_ENABLE_NEWS_AUTOSCROLL;
	config.isBrand = doc["isBrand"] | default_ENABLE_BRAND;
	config.isBrandAS = doc["isBrandAS"] | default_ENABLE_BRAND_AUTOSCROLL;
	config.isQuote = doc["isQuote"] | default_ENABLE_DAILY_QUOTE;
	config.isQuoteAS = doc["isQuoteAS"] | default_ENABLE_DAILY_QUOTE_AUTOSCROLL;
	config.isQuiz = doc["isQuiz"] | default_ENABLE_DAILY_QUIZ;
	config.isQuizAS = doc["isQuizAS"] | default_ENABLE_DAILY_QUIZ_AUTOSCROLL;
	config.refreshRate = doc["refreshRate"] | default_SERVICES_DATA_REFRESH;
	config.TIMEZONE = doc["TIMEZONE"] | default_TIMEZONE;
	config.is24hour = doc["is24hour"] | default_IS_24HOUR;
	config.isPM = doc["isPM"] | default_IS_PM;
	config.isFlash = doc["isFlash"] | default_FLASH_ON_SECONDS;
	config.WAPIKEY = doc["WAPIKEY"] | default_W_APIKEY;
	config.CityID = doc["CityID"] | default_W_CITYIDs[0];
	config.SHOW_CITY = doc["SHOW_CITY"] | default_SHOW_CITY;
	config.SHOW_CONDITION = doc["SHOW_CONDITION"] | default_SHOW_CONDITION;
	config.SHOW_HUMIDITY = doc["SHOW_HUMIDITY"] | doc["SHOW_HIMIDITY"] | default_SHOW_HUMIDITY;
	config.SHOW_WIND = doc["SHOW_WIND"] | default_SHOW_WIND;
	config.SHOW_WINDDIR = doc["SHOW_WINDDIR"] | default_SHOW_WINDDIR;
	config.SHOW_PRESSURE = doc["SHOW_PRESSURE"] | default_SHOW_PRESSURE;
	config.SHOW_HIGHLOW = doc["SHOW_HIGHLOW"] | default_SHOW_HIGHLOW;
	config.isMetric = doc["isMetric"] | default_IS_METRIC;
	config.newsApiKey = doc["newsApiKey"] | default_NEWS_API_KEY;
	config.newsSource = doc["newsSource"] | default_NEWS_SOURCE;
	config.brandText = doc["brandText"] | default_BRAND_TEXT;
	config.quoteUrl = doc["quoteUrl"] | default_DAILY_QUOTE_URL;
	config.quizUrl = doc["quizUrl"] | default_DAILY_QUIZ_URL;
	config.quizHour = doc["quizHour"] | default_DAILY_QUIZ_SOLUTION_HOUR;
	config.ledIntensity = doc["ledIntensity"] | default_DISPLAY_INTENSITY;
	config.ledDisplayTime = doc["ledDisplayTime"] | default_DISPLAY_SPEED_TIME;
	config.minutesScroll = doc["minutesScroll"] | default_MINUTES_TO_SCROLL;
	config.dTurnOn = doc["dTurnOn"] | default_DISPLAY_TURN_ON;
	config.dTurnOff = doc["dTurnOff"] | default_DISPLAY_TURN_OFF;
	strlcpy(config.WIFI_SSID, doc["WIFI_SSID"] | default_WIFI_SSID, sizeof(config.WIFI_SSID));
	strlcpy(config.WIFI_PASSWORD, doc["WIFI_PASSWORD"] | default_WIFI_PASSWORD, sizeof(config.WIFI_PASSWORD));
	config.blePinCode = doc["blePinCode"] | default_BLE_PIN;
	config.lang = doc["lang"] | default_LANGUAGE;

	// Close the file (File's destructor doesn't close the file)
  	configFile.close();

}

void writeConfigurations() {
  	// Write to temp file first, then rename for safety against power loss
  	File file = SPIFFS.open("/settings_tmp.json", FILE_WRITE);
  	if (!file) {
    	Serial.println(F("Failed to create temp file for writing configurations"));
    	return;
  	}
	JsonDocument doc;

  	// Set the values
  	doc["isClock"]			= config.isClock;
	doc["isClockAS"]		= config.isClockAS;
	doc["isCalendar"]		= config.isCalendar;
	doc["isCalAS"]			= config.isCalAS;
	doc["isWeather"]		= config.isWeather;
	doc["isWeaAS"]			= config.isWeaAS;
	doc["isNews"]			= config.isNews;
	doc["isNewsAS"]			= config.isNewsAS;
	doc["isBrand"]			= config.isBrand;
	doc["isBrandAS"]		= config.isBrandAS;
	doc["isQuote"] 			= config.isQuote;
	doc["isQuoteAS"]		= config.isQuoteAS;
	doc["isQuiz"]			= config.isQuiz;
	doc["isQuizAS"]			= config.isQuizAS;
	doc["refreshRate"]		= config.refreshRate;
	doc["TIMEZONE"]			= config.TIMEZONE;
	doc["is24hour"]			= config.is24hour;
	doc["isPM"]				= config.isPM;
	doc["isFlash"]			= config.isFlash;
	doc["WAPIKEY"]			= config.WAPIKEY;
	doc["CityID"]			= config.CityID;
	doc["SHOW_CITY"]		= config.SHOW_CITY;
	doc["SHOW_CONDITION"]	= config.SHOW_CONDITION;
	doc["SHOW_HUMIDITY"]	= config.SHOW_HUMIDITY;
	doc["SHOW_WIND"]		= config.SHOW_WIND;
	doc["SHOW_WINDDIR"]		= config.SHOW_WINDDIR;
	doc["SHOW_PRESSURE"]	= config.SHOW_PRESSURE;
	doc["SHOW_HIGHLOW"]		= config.SHOW_HIGHLOW;
	doc["isMetric"]			= config.isMetric;
	doc["newsApiKey"]		= config.newsApiKey;
	doc["newsSource"]		= config.newsSource;
	doc["brandText"]		= config.brandText;
	doc["quoteUrl"]			= config.quoteUrl;
	doc["quizUrl"]			= config.quizUrl;
	doc["quizHour"]			= config.quizHour;
	doc["ledIntensity"]		= config.ledIntensity;
	doc["ledDisplayTime"]	= config.ledDisplayTime;
	doc["minutesScroll"] 	= config.minutesScroll;
	doc["dTurnOn"]			= config.dTurnOn;
	doc["dTurnOff"]			= config.dTurnOff;
	doc["WIFI_SSID"]		= config.WIFI_SSID;
	doc["WIFI_PASSWORD"]	= config.WIFI_PASSWORD;
	doc["blePinCode"]		= config.blePinCode;
	doc["lang"]				= config.lang;

  	// Serialize JSON to file
  	if (serializeJson(doc, file) == 0) {
    	Serial.println(F("Failed to write to file"));
		file.close();
		SPIFFS.remove("/settings_tmp.json");
		return;
  	}

  	// Close the file (File's destructor doesn't close the file)
  	file.close();

	// Atomic-ish swap: remove old, rename new
	SPIFFS.remove("/settings.json");
	SPIFFS.rename("/settings_tmp.json", "/settings.json");
}
