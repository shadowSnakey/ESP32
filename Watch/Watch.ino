#include <HardwareSerial.h>
#include <TinyGPSPlus.h>
#include "TFT_eSPI.h"
#include <math.h>
#include <Wire.h>
#include <Adafruit_BMP280.h>

HardwareSerial gpsSerial(1);

#ifdef EPAPER_ENABLE
EPaper epaper;
#endif

// GPS
#define GPS_RX_PIN D1
#define GPS_TX_PIN -1
#define GPS_VCC_PIN D0

// pressure
#define P_VCC_PIN D7
#define P_SCL_PIN D8
#define P_SDA_PIN D9

TinyGPSPlus gps;

const long refreshInterval = 60000;
unsigned long lastRefreshTime = 0;
double RxAltitude;
String Date, Time;

float initial_pressure;
struct PressureData {
  unsigned long timestamp;
  float pressure_hPa;
};
const int historySize = 12;
PressureData pressureHistory[historySize];
int currentIndex = 0; // Tracks the current position in the array
unsigned long lastReadTime = 0;
const unsigned long readInterval = 15 * 60 * 1000; // 15 minutes in milliseconds

// Create the BMP280 sensor object, passing the I2C object in the constructor
Adafruit_BMP280 bmp(&Wire);

void setup() {
    //Serial.begin(115200); // For debugging
    gpsSerial.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

    // pinMode(GPS_VCC_PIN, OUTPUT);
    // digitalWrite(GPS_VCC_PIN, HIGH);
    pinMode(P_VCC_PIN, OUTPUT);
    digitalWrite(P_VCC_PIN, HIGH);
    delay(100);

    //Pressure monitor begins
    Wire.begin(P_SDA_PIN, P_SCL_PIN);

    bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                  Adafruit_BMP280::SAMPLING_X2,
                  Adafruit_BMP280::SAMPLING_X16,
                  Adafruit_BMP280::FILTER_X16,
                  Adafruit_BMP280::STANDBY_MS_500);

  initial_pressure = bmp.readPressure() / 100;


#ifdef EPAPER_ENABLE
    epaper.begin();
    epaper.fillScreen(TFT_WHITE);
    epaper.setRotation(1);
#endif
}

void loop() {
    // Process GPS data
    displayText(10, 10, "Temp", String(bmp.readTemperature()));
    // while (gpsSerial.available() > 0) {
    //     if (gps.encode(gpsSerial.read())) {
    //         displayLocationInfo();
    //     }
    // }
    float relative_altitude = bmp.readAltitude(initial_pressure);

  if (millis() - lastReadTime >= readInterval) {
    takeReading();
    predictRain();
  }
}

void displayLocationInfo() {

    // Format date and time
    char date_str[11];
    if (gps.date.isValid()) {
        sprintf(date_str, "%02d/%02d/%04d", gps.date.day(), gps.date.month(), gps.date.year());
        Date = date_str;
    }

   if (gps.time.isValid()) {
        // Get UTC hour and minute
        int hourUTC = gps.time.hour();
        int minuteUTC = gps.time.minute();

        // Convert to IST by adding 5 hours and 30 minutes
        int totalMinutesUTC = hourUTC * 60 + minuteUTC;
        int totalMinutesIST = totalMinutesUTC + 330; // 5 hours * 60 + 30 minutes = 330 minutes

        // Calculate IST hour and minute, handling day overflow
        int hourIST = (totalMinutesIST / 60) % 24;
        int minuteIST = totalMinutesIST % 60;

        // Convert to 12-hour format with AM/PM
        String ampm = "AM";
        if (hourIST >= 12) {
            ampm = "PM";
        }
        if (hourIST > 12) {
            hourIST -= 12;
        }
        if (hourIST == 0) {
            hourIST = 12; // Midnight is 12 AM
        }

        // Format the time string
        char time_str[12];
        sprintf(time_str, "%02d:%02d %s", hourIST, minuteIST, ampm.c_str());
        Time = time_str;
    }
    
    // Check if enough time has passed to refresh the display
    if ((millis() - lastRefreshTime) >= refreshInterval) {
        //updateDisplay();
        displayText(10, 10, "Temp", String(bmp.readTemperature()));
        lastRefreshTime = millis();
    }
}

void updateDisplay() {
    RxAltitude = gps.altitude.meters();

#ifdef EPAPER_ENABLE
    epaper.fillScreen(TFT_WHITE);
    
    epaper.setCursor(10, 10);
    epaper.print("Time: ");
    epaper.println(Time);
    
    epaper.setCursor(10, 20);
    epaper.print("Date: ");
    epaper.println(Date);

    epaper.setCursor(10, 30);
    epaper.print("Altitude: ");
    epaper.println(RxAltitude);

    epaper.setCursor(10, 40);
    epaper.print("Pressure: ");
    epaper.println(bmp.readPressure() / 100);

    epaper.setCursor(10, 50);
    epaper.print("Temperature: ");
    epaper.println(bmp.readTemperature());

    epaper.update();
#endif
}

void takeReading() {
  // Store the current pressure and time in the array
  pressureHistory[currentIndex].timestamp = millis();
  pressureHistory[currentIndex].pressure_hPa = bmp.readPressure() / 100.0F;

  // Move to the next index, wrapping around to the start of the array
  currentIndex = (currentIndex + 1) % historySize;
  lastReadTime = millis();
}

void predictRain() {
  // If the array is not yet full, there's not enough data to predict
  if (currentIndex < historySize && millis() < readInterval * historySize) {
    Serial.println("Gathering more data for a prediction...");
    return;
  }

  float mostRecentPressure;
  
  // Get the most recent pressure reading
  if (currentIndex == 0) {
    // If the index has wrapped around, the most recent reading is at the end of the array
    mostRecentPressure = pressureHistory[historySize - 1].pressure_hPa;
  } else {
    // Otherwise, it's the element before the current index
    mostRecentPressure = pressureHistory[currentIndex - 1].pressure_hPa;
  }

  // Calculate the average of all historical pressure readings in the array
  float sumPressure = 0;
  for (int i = 0; i < historySize; i++) {
    sumPressure += pressureHistory[i].pressure_hPa;
  }
  float averagePressure = sumPressure / historySize;

//   Serial.print("Most Recent Pressure: ");
//   Serial.print(mostRecentPressure);
//   Serial.print(" hPa | Average Pressure: ");
//   Serial.print(averagePressure);
//   Serial.println(" hPa");

  // Determine the trend and make a prediction
  float pressureChange = mostRecentPressure - averagePressure;

//   if (pressureChange < -0.5) { // A rapid drop of more than 0.5 hPa
//     Serial.println("Rainfall Prediction: High likelihood of rain or a storm. 🌧️");
//   } else if (pressureChange < -0.1) { // A slow, steady drop
//     Serial.println("Rainfall Prediction: Increased chance of rain. 🌦️");
//   } else if (pressureChange > 0.5) { // A rapid increase in pressure
//     Serial.println("Rainfall Prediction: Fair weather likely. ☀️");
//   } else {
//     // Pressure is relatively stable
//     Serial.println("Rainfall Prediction: Little to no change in weather. ☁️");
//   }
}

void displayText(int x, int y, String title, String data) {
#ifdef EPAPER_ENABLE
  epaper.fillScreen(TFT_WHITE);
  epaper.setCursor(x, y);
  epaper.print(title);
  epaper.println(data);
  epaper.update();
#endif
}