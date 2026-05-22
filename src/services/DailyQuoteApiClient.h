#pragma once

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

#include <ArduinoJson.h>
//#include <Client.h>
//#include <JsonStreamingParser.h> // --> https://github.com/squix78/json-streaming-parser

class DailyQuoteApiClient {

  private:
    String dailyQuote = "";
    String myWebAppUrl = "";
    int cachedDate = 0;  // YYYYMMDD format
  
  public:
    DailyQuoteApiClient(String WebAppUrl);
    void setQuoteSource(String source);
    void updateDailyQuote();
    
    bool callOnceDay = true;
    String getDailyQuote();

};