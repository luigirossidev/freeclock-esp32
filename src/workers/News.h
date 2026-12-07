#pragma once

#include <Arduino.h>
#include "Debug.h"
#include "workers/FileMemorySettings.h"
#include "translations/lang.h"
#include "services/NewsApiClient.h"

class NewsClass {
  
public:
    int newsIndex = 0;

    void getNewsData(NewsApiClient &newsClient){
        // Call News API to receive Data
        newsClient.updateNews();
    }

    String getNewsText(NewsApiClient &newsClient){
        String msg;
        msg += tr->NEWS_TITLEMSG;
        msg += " " + config.newsSource + ": " + newsClient.getTitle(newsIndex) + " ";
        // max 10 news
        newsIndex += 1;
        if (newsIndex > 9) {
          newsIndex = 0;
        }
        return msg;
    }


};
NewsClass news;