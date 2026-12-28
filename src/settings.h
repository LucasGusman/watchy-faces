#pragma once
#include <Watchy.h>

// Weather is optional and off here. To use it in a face, get your own free key
// from openweathermap.org, fill in the four values and call getWeatherData().
static const watchySettings SETTINGS{
    .cityID = "",
    .lat = "",
    .lon = "",
    .weatherAPIKey = "",
    .weatherURL = "http://api.openweathermap.org/data/2.5/weather?lat={lat}&lon={lon}&lang={lang}&units={units}&appid={apiKey}",
    .weatherUnit = "imperial",
    .weatherLang = "en",
    .weatherUpdateInterval = 30,
    .ntpServer = "pool.ntp.org",
    .gmtOffset = -5 * 3600,  // US Eastern, winter. Phone sync replaces this.
    .vibrateOClock = false,
};
