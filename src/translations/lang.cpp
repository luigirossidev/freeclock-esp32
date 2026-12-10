#include "lang.h"

// ==================== Italiano (default) ====================
static const Strings STR_IT = {
    "it",
    "Ciao!",
    "Notizie",
    "Frase del Giorno",
    "Indovinello del Giorno",
    "--SOLUZIONE",
    "dopo le ",
    "min/max:",
    "Umidita':",
    "Vento:",
    "Pressione:",
    { "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
      "S", "SSO", "SO", "OSO", "O", "ONO", "NO", "NNO" },
    { "Domenica", "Lunedi'", "Martedi'", "Mercoledi'", "Giovedi'", "Venerdi'", "Sabato" },
    { "Gennaio", "Febbraio", "Marzo", "Aprile", "Maggio", "Giugno",
      "Luglio", "Agosto", "Settembre", "Ottobre", "Novembre", "Dicembre" },
    "Sveglia",
    "Sveglia posticipata di ",
};

// ==================== English ====================
static const Strings STR_EN = {
    "en",
    "Hello",
    "News",
    "Daily Quote",
    "Daily Riddle",
    "--SOLUTION",
    "after ",
    "high/low:",
    "Humidity:",
    "Wind:",
    "Pressure:",
    { "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
      "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW" },
    { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" },
    { "January", "February", "March", "April", "May", "June",
      "July", "August", "September", "October", "November", "December" },
    "Alarm",
    "Alarm snoozed for ",
};

// ==================== Espanol ====================
static const Strings STR_ES = {
    "es",
    "Hola!",
    "Noticias",
    "Frase del Dia",
    "Adivinanza del Dia",
    "--SOLUCION",
    "despues de las ",
    "min/max:",
    "Humedad:",
    "Viento:",
    "Presion:",
    { "N", "NNE", "NE", "ENE", "E", "ESE", "SE", "SSE",
      "S", "SSO", "SO", "OSO", "O", "ONO", "NO", "NNO" },
    { "Domingo", "Lunes", "Martes", "Miercoles", "Jueves", "Viernes", "Sabado" },
    { "Enero", "Febrero", "Marzo", "Abril", "Mayo", "Junio",
      "Julio", "Agosto", "Septiembre", "Octubre", "Noviembre", "Diciembre" },
    "Alarma",
    "Alarma pospuesta ",
};

static const Strings* const LANGUAGES[] = { &STR_IT, &STR_EN, &STR_ES };
static const size_t LANGUAGE_COUNT = sizeof(LANGUAGES) / sizeof(LANGUAGES[0]);

const Strings* tr = &STR_IT;

static const Strings* findLanguage(const String& code) {
    for (size_t i = 0; i < LANGUAGE_COUNT; i++) {
        if (code.equalsIgnoreCase(LANGUAGES[i]->code)) return LANGUAGES[i];
    }
    return nullptr;
}

bool isSupportedLanguage(const String& code) {
    return findLanguage(code) != nullptr;
}

bool setLanguage(const String& code) {
    const Strings* found = findLanguage(code);
    tr = found ? found : &STR_IT;
    return found != nullptr;
}
