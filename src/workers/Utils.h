#pragma once

#include <TimeLib.h>
#include "workers/FileMemorySettings.h"

int getMinutesFromLastRefresh(long lastEpoch) {
  int minutes = (now() - lastEpoch) / 60;
  return minutes;
}

String getTempSymbol(bool forWeb) {
  String rtnValue = "F";
  if (config.isMetric) {
    rtnValue = "C";
  }
  if (forWeb) {
    rtnValue = "°" + rtnValue;
  } else {
    // ° in ASCII Table Chars
    rtnValue = char(176) + rtnValue;
  }
  return rtnValue;
}

String getTempSymbol() {
  return getTempSymbol(false);
}

String getSpeedSymbol() {
  String rtnValue = "mph";
  if (config.isMetric) {
    rtnValue = "kph";
  }
  return rtnValue;
}

String getPressureSymbol()
{
  String rtnValue = "";
  if (config.isMetric)
  {
    rtnValue = "mb";
  }
  return rtnValue;
}
