#pragma once

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#include <ArduinoJson.h>
//#include <Client.h>
//#include <JsonStreamingParser.h> // --> https://github.com/squix78/json-streaming-parser

class DailyQuizApiClient {

  private:
    String dailyQuiz = "";
    String dailyQuizSolution = "";
    String myWebAppUrl = "";
    int cachedDate = 0;  // YYYYMMDD format
    String cachedLang = "";  // language of the cached content
  
  public:
    DailyQuizApiClient(String WebAppUrl);
    void setQuizSource(String source);
    void updateDailyQuiz();
    
    bool callOnceDay = true;
    String getDailyQuiz();
    String getDailyQuizSolution();

};