#include "TFT_eSPI.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>

#ifdef EPAPER_ENABLE
EPaper epaper;
#endif

// Wi-Fi credentials
const char* ssid = "tj";
const char* password = "12345678";

// OpenWeatherMap API credentials
const String openWeatherMapApiKey = "ae1a1da47f8f31f99e1ebef2454449f5";
const String cityID = "7279600";

// Time settings
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 19800; // Time offset for IST (+5:30)
const int daylightOffset_sec = 0;

// Timer for screen refresh
 const long refreshInterval = 600000; // 60 seconds
 unsigned long lastRefreshTime = 0;

void setup() {

#ifdef EPAPER_ENABLE
    epaper.begin();
    epaper.fillScreen(TFT_WHITE);
    epaper.setRotation(1);
#endif

    // Connect to Wi-Fi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
    }

    // Configure and get time from NTP server
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

    updateDisplay();
}

void loop() {
     if ((millis() - lastRefreshTime) >= refreshInterval) {
         updateDisplay();
         lastRefreshTime = millis();
     }
}

void updateDisplay() {
    // Fetch time
    struct tm timeinfo;
    getLocalTime(&timeinfo);
    char timeStr[9];
    char dateStr[12];
    strftime(timeStr, sizeof(timeStr), "%I:%M %P", &timeinfo);
    strftime(dateStr, sizeof(dateStr), "%d %b %Y", &timeinfo);

    // Fetch weather data
    String payload = "";
    if (WiFi.status() == WL_CONNECTED) {
        HTTPClient http;
        String serverPath = "http://api.openweathermap.org/data/2.5/weather?id=" + cityID + "&appid=" + openWeatherMapApiKey + "&units=metric";
        http.begin(serverPath.c_str());
        int httpResponseCode = http.GET();
        if (httpResponseCode > 0) {
            payload = http.getString();
        }
        http.end();
    }

    // Parse JSON data
    StaticJsonDocument<256> doc;
    deserializeJson(doc, payload);

    float temp = doc["main"]["temp"];
    const char* weatherDescription = doc["weather"][0]["description"];

#ifdef EPAPER_ENABLE
    epaper.fillScreen(TFT_WHITE);
    epaper.setTextSize(2);
    epaper.setCursor(10, 10);
    epaper.print("Time: ");
    epaper.println(timeStr);
    
    epaper.setCursor(10, 40);
    epaper.print("Date: ");
    epaper.println(dateStr);
    
    epaper.setCursor(10, 70);
    epaper.setTextSize(1);
    epaper.print("Temp: ");
    epaper.print(temp);
    epaper.println(" C");

    epaper.setCursor(10, 90);
    epaper.print("Weather: ");
    epaper.println(weatherDescription);

    epaper.update(); // Update the e-paper display
#endif
}