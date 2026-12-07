#pragma once

#include <Arduino.h>
#include "Debug.h"
#include "workers/FileMemorySettings.h"
#include "translations/lang.h"
#include "services/DailyQuizApiClient.h"
#include <TimeLib.h>

class DailyQuizClass {
  
public:

    void getQuizData(DailyQuizApiClient &dailyQuizClient){
        // Call News API to receive Data
        dailyQuizClient.updateDailyQuiz();
    }

    String getQuizText(DailyQuizApiClient &dailyQuizClient){
        String msg;
        msg += tr->QUIZ_TITLEMSG;
        msg += ": " + dailyQuizClient.getDailyQuiz() + " ";

        msg += tr->QUIZ_SOLUTIONMSG;
        int currentHour = hour();
        if (currentHour >= config.quizHour){
            msg += ": " + dailyQuizClient.getDailyQuizSolution() + " ";
        }else{
            msg += ": ";
            msg += tr->QUIZ_SOLUTION_NONE_MSG;
            msg += String(config.quizHour) + " ";
        }
        
        return msg;
    }


};
DailyQuizClass dailyQuiz;