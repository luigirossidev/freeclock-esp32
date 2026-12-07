#pragma once

#include <Arduino.h>
#include "Debug.h"
#include "Settings.h"
#include "translations/lang.h"
#include "services/DailyQuoteApiClient.h"

class DailyQuoteClass {
  
public:

    void getQuoteData(DailyQuoteApiClient &dailyQuoteClient){
        // Call News API to receive Data
        dailyQuoteClient.updateDailyQuote();
    }

    String getQuoteText(DailyQuoteApiClient &dailyQuoteClient){
        String msg;
        msg += tr->QUOTE_TITLEMSG;
        msg += ": " + dailyQuoteClient.getDailyQuote() + " ";
        
        return msg;
    }


};
DailyQuoteClass dailyQuote;