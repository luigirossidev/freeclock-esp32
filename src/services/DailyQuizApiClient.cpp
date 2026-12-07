#include "DailyQuizApiClient.h"
#include <TimeLib.h>
#include "translations/lang.h"

DailyQuizApiClient::DailyQuizApiClient(String WebAppUrl){
    // Constructor
    myWebAppUrl = WebAppUrl;
}

void DailyQuizApiClient::setQuizSource(String source){
    myWebAppUrl = source;
}

void DailyQuizApiClient::updateDailyQuiz() {
  if (myWebAppUrl == "") {
    dailyQuiz = "";
    return; // nothing to do here
  }
  // Skip if NTP not yet synced (year < 2024 means clock is not set)
  if (year() < 2024) {
    Serial.println("NTP not synced yet, skipping daily quiz fetch.");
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
  // https://freeclock.matesemakers.it/api/daily/riddle/{lang}
  // Se per la lingua scelta non ci sono contenuti (404) si ripiega sull'URL
  // senza lingua: il portale usa l'italiano, i server meno recenti lo supportano.
  String baseUrl = myWebAppUrl + "/api/daily/riddle";
  String apiGetData = baseUrl + "/" + lang;
  String result = "";

  for (int attempt = 0; attempt < 2; attempt++) {
    HTTPClient http;
    WiFiClientSecure secureClient;
    secureClient.setInsecure();

    Serial.println("Getting Daily Quiz Data");
    Serial.println(apiGetData);

    if (apiGetData.startsWith("https")) {
      http.begin(secureClient, apiGetData);
    } else {
      http.begin(apiGetData);
    }
    http.setTimeout(15000);
    int httpCode = http.GET();

    if (httpCode <= 0) {  // connection failed
      http.end();
      cachedDate = 0;
      Serial.println("connection for daily quiz data failed: " + String(apiGetData));
      Serial.println();
      return;
    }

    Serial.printf("[HTTP] GET... code: %d\n", httpCode);
    if (httpCode == HTTP_CODE_OK) {
      result = http.getString();
    }
    http.end();

    if (httpCode == HTTP_CODE_NOT_FOUND && attempt == 0) {
      Serial.println("No daily quiz for language '" + lang + "', using default");
      apiGetData = baseUrl;
      continue;
    }
    break;
  }

  // Validate and extract JSON
  int startIdx = result.indexOf("{");
  int endIdx = result.lastIndexOf("}");
  if (startIdx == -1 || endIdx == -1 || endIdx <= startIdx) {
    Serial.println(F("Invalid JSON response for daily quiz"));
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
    Serial.println(F("Daily Quiz Data Parsing failed!"));
    return;
  }

  dailyQuiz = doc["data"]["riddle"] | "";
  dailyQuizSolution = doc["data"]["solution"] | "";

  Serial.println("daily quiz found: " + dailyQuiz);
  Serial.println("daily quiz solution found: " + dailyQuizSolution);

  Serial.println();
}

String DailyQuizApiClient::getDailyQuiz() {
  return dailyQuiz;
}
String DailyQuizApiClient::getDailyQuizSolution() {
  return dailyQuizSolution;
}
