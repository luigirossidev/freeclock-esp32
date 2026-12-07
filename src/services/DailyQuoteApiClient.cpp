#include "DailyQuoteApiClient.h"
#include <TimeLib.h>
#include "translations/lang.h"

DailyQuoteApiClient::DailyQuoteApiClient(String WebAppUrl){
    // Constructor
    myWebAppUrl = WebAppUrl;
}

void DailyQuoteApiClient::setQuoteSource(String source){
    myWebAppUrl = source;
}

void DailyQuoteApiClient::updateDailyQuote() {
  if (myWebAppUrl == "") {
    dailyQuote = "";
    return; // nothing to do here
  }
  // Skip if NTP not yet synced (year < 2024 means clock is not set)
  if (year() < 2024) {
    Serial.println("NTP not synced yet, skipping daily quote fetch.");
    return;
  }
  int todayDate = year() * 10000 + month() * 100 + day();  // YYYYMMDD
  String lang = tr->code;
  if (todayDate == cachedDate && lang == cachedLang && callOnceDay == true){
    Serial.println("Api already called this day.");
    return; // api must call once a day
  }else{
    cachedDate = todayDate;
    cachedLang = lang;
  }
  HTTPClient http;
  WiFiClientSecure secureClient;
  secureClient.setInsecure();

  // https://freeclock.matesemakers.it/api/daily/quote
  String apiGetData = myWebAppUrl + "/api/daily/quote?lang=" + lang;

  Serial.println("Getting Daily Quote Data");
  Serial.println(apiGetData);

  if (apiGetData.startsWith("https")) {
    http.begin(secureClient, apiGetData);
  } else {
    http.begin(apiGetData);
  }
  http.setTimeout(15000);
  int httpCode = http.GET();

  String result = "";

  if (httpCode > 0) {  // checks for connection
    Serial.printf("[HTTP] GET... code: %d\n", httpCode);
    if(httpCode == HTTP_CODE_OK) {
      result = http.getString();
    }
    http.end();
  } else {
    cachedDate = 0;
    Serial.println("connection for daily quote data failed: " + String(apiGetData));
    Serial.println();
    return;
  }

  // Validate and extract JSON
  int startIdx = result.indexOf("{");
  int endIdx = result.lastIndexOf("}");
  if (startIdx == -1 || endIdx == -1 || endIdx <= startIdx) {
    Serial.println(F("Invalid JSON response for daily quote"));
    cachedDate = 0;
    return;
  }
  result = result.substring(startIdx, endIdx + 1);

  Serial.println("Results:");
  Serial.println(result);
  Serial.println("End");

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, result);

  if (error) {
    cachedDate = 0;
    Serial.println(F("Daily Quote Data Parsing failed!"));
    return;
  }

  dailyQuote = doc["data"]["quote"] | "";

  Serial.println("daily quote found: " + dailyQuote);

  Serial.println();
}

String DailyQuoteApiClient::getDailyQuote() {
  return dailyQuote;
}
