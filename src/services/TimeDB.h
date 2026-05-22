/** The MIT License (MIT)

Copyright (c) 2019 magnum129@github

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#pragma once
#include <Arduino.h>
#include <TimeLib.h>
#include "translations/lang.h"

namespace TimeFormat {

    inline String getDayName() {
        switch (weekday()) {
            case 1: return TIMEDB_SUNDAY;
            case 2: return TIMEDB_MONDAY;
            case 3: return TIMEDB_TUESDAY;
            case 4: return TIMEDB_WEDNESDAY;
            case 5: return TIMEDB_THURSDAY;
            case 6: return TIMEDB_FRIDAY;
            case 7: return TIMEDB_SATURDAY;
            default: return "";
        }
    }

    inline String getMonthName() {
        switch (month()) {
            case 1:  return TIMEDB_JAN;
            case 2:  return TIMEDB_FEB;
            case 3:  return TIMEDB_MAR;
            case 4:  return TIMEDB_APR;
            case 5:  return TIMEDB_MAY;
            case 6:  return TIMEDB_JUNE;
            case 7:  return TIMEDB_JULY;
            case 8:  return TIMEDB_AUG;
            case 9:  return TIMEDB_SEP;
            case 10: return TIMEDB_OCT;
            case 11: return TIMEDB_NOV;
            case 12: return TIMEDB_DEC;
            default: return "";
        }
    }

    inline String getAmPm() {
        return isPM() ? "PM" : "AM";
    }

    inline String zeroPad(int number) {
        if (number < 10) {
            return "0" + String(number);
        }
        return String(number);
    }

} // namespace TimeFormat
