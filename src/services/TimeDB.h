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
        int d = weekday();  // 1 = Sunday
        return (d >= 1 && d <= 7) ? String(tr->DAYS[d - 1]) : String("");
    }

    inline String getMonthName() {
        int m = month();    // 1 = January
        return (m >= 1 && m <= 12) ? String(tr->MONTHS[m - 1]) : String("");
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
