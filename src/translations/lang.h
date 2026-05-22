#pragma once

// To Add New language, clone it folder, translate strings, and edit define below
#define LANG_IT true                        // Italian Language: edit to LANG_EN for English

#ifdef LANG_IT
    // Italian translation
    #include "it/tr_main.h"
    #include "it/tr_openweather.h"
    #include "it/tr_timedb.h"
#endif

#ifdef LANG_EN
    // English translation
    #include "en/tr_main.h"
    #include "en/tr_openweather.h"
    #include "en/tr_timedb.h"
#endif
