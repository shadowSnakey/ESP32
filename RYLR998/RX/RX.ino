#include <HardwareSerial.h>
#include <TinyGPSPlus.h>
#include "TFT_eSPI.h"
#include <math.h>

// Define EPAPER_ENABLE to use the e-paper display
// #define EPAPER_ENABLE // Uncomment this line if you are using an e-paper display

HardwareSerial LoRaSerial(0);
HardwareSerial gpsSerial(1);

#ifdef EPAPER_ENABLE
EPaper epaper;
#endif

// Pin definitions
const int LORA_RX_PIN = D7;
const int LORA_TX_PIN = D6;
#define GPS_RX_PIN GPIO_NUM_4
#define GPS_TX_PIN -1

TinyGPSPlus gps;

const long refreshInterval = 60000; // 120 seconds (2 minutes)
unsigned long lastRefreshTime = 0;

String msg;
double TxLat, TxLon, TxAltitude, TxSpeed, TxCourse;
unsigned long TxSatellites;
String TxLatD, TxLonD;

double RxLat, RxLon, RxAltitude, RxSpeed, RxCourse;
unsigned long RxSatellites;
String RxLatD, RxLonD, Date, Time;

int varInMsg = 12;
int commasInMsg = varInMsg - 1;
int keyPos[20];
String txId, dataLen, rssi, snr;

void setup() {
    //Serial.begin(115200); // For debugging
    gpsSerial.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
    LoRaSerial.begin(115200, SERIAL_8N1, LORA_RX_PIN, LORA_TX_PIN);

#ifdef EPAPER_ENABLE
    epaper.begin();
    epaper.fillScreen(TFT_WHITE);
    epaper.setRotation(1);
#endif

    delay(1000);
    sendCmd("AT+ADDRESS=102");
    delay(1000);
    sendCmd("AT+NETWORKID=5");
    delay(1000);
    sendCmd("AT+BAND=865000000");
    delay(1000);
}

void loop() {
    // Process GPS data
    while (gpsSerial.available() > 0) {
        if (gps.encode(gpsSerial.read())) {
            displayLocationInfo();
        }
    }

    // Process LoRa data
    if (LoRaSerial.available()) {
        msg = LoRaSerial.readStringUntil('\n'); // Read until newline
        msg.trim();
        parseLoRaMessage(msg);
    }
}

void parseLoRaMessage(String message) {
    if (message.length() > 0) {
        // Find comma positions
        keyPos[0] = -1; // Initialize first position
        for (int i = 1; i <= commasInMsg; i++) {
            keyPos[i] = message.indexOf(',', keyPos[i - 1] + 1);
            if (keyPos[i] == -1) {
                // Handle incomplete message
                return;
            }
        }
        
        // Parse the message substrings
        txId = message.substring(5, keyPos[1]);
        dataLen = message.substring(keyPos[1] + 1, keyPos[2]);
        TxLat = (message.substring(keyPos[2] + 1, keyPos[3])).toDouble();
        TxLatD = message.substring(keyPos[3] + 1, keyPos[4]);
        TxLon = (message.substring(keyPos[4] + 1, keyPos[5])).toDouble();
        TxLonD = message.substring(keyPos[5] + 1, keyPos[6]);
        TxSatellites = (message.substring(keyPos[6] + 1, keyPos[7])).toInt();
        TxAltitude = (message.substring(keyPos[7] + 1, keyPos[8])).toDouble();
        TxSpeed = (message.substring(keyPos[8] + 1, keyPos[9])).toDouble();
        TxCourse = (message.substring(keyPos[9] + 1, keyPos[10])).toDouble();
        rssi = message.substring(keyPos[10] + 1, keyPos[11]);
        snr = message.substring(keyPos[11] + 1);
        
        // Print the parsed data for debugging
        // Serial.println("--- LoRa Message Parsed ---");
        // Serial.println("TxID: " + txId);
        // Serial.println("TxLat: " + String(TxLat, 6) + " " + TxLatD);
        // Serial.println("TxLon: " + String(TxLon, 6) + " " + TxLonD);
        // Serial.println("---");
    }
}

void sendCmd(String cmd) {
    LoRaSerial.println(cmd);
    delay(500);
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
        updateDisplay();
        lastRefreshTime = millis();
    }
}

void updateDisplay() {
    RxLat = gps.location.lat();
    RxLatD = gps.location.rawLat().negative ? "S" : "N";
    RxLon = gps.location.lng();
    RxLonD = gps.location.rawLng().negative ? "W" : "E";
    RxSatellites = gps.satellites.value();
    RxAltitude = gps.altitude.meters();
    RxSpeed = gps.speed.kmph();
    RxCourse = gps.course.deg();

    double distance = 0.0;
    double bearing = 0.0;
    if (RxLat != 0 && RxLon != 0 && TxLat != 0 && TxLon != 0) {
        distance = haversine(RxLat, RxLon, TxLat, TxLon);
        bearing = calculateBearing(RxLat, RxLon, TxLat, TxLon);
    }

#ifdef EPAPER_ENABLE
    epaper.fillScreen(TFT_WHITE);
    
    epaper.setCursor(10, 10);
    epaper.print("Time: ");
    epaper.println(Time);
    
    epaper.setCursor(10, 20);
    epaper.print("Date: ");
    epaper.println(Date);

    epaper.setCursor(10, 30);
    epaper.print("Dist: ");
    epaper.print(String(distance, 2));
    epaper.println(" km");
    
    epaper.setCursor(10, 90);
    epaper.setTextSize(1);
    epaper.print("RxLat: ");
    epaper.println(String(RxLat,6) + RxLatD);

    epaper.setCursor(10, 100);
    epaper.print("RxLon: ");
    epaper.println(String(RxLon,6) + RxLonD );

    epaper.setCursor(140, 90);
    epaper.print("TxLat: ");
    epaper.println(String(TxLat,6) + TxLatD);

    epaper.setCursor(140, 100);
    epaper.print("TxLon: ");
    epaper.println(String(TxLon,6) + TxLonD);

    if (distance > 0) {
        int centerX = 160;
        int centerY = 50;
        int arrowLength = 20;
        int arrowHeadSize = 8;

        // Convert bearing to radians for trigonometric functions
        double bearingRad = radians(bearing);

        // Calculate end point of the arrow line
        int endX = centerX + arrowLength * sin(bearingRad);
        int endY = centerY - arrowLength * cos(bearingRad);

        // Draw the line
        epaper.drawLine(centerX, centerY, endX, endY, TFT_BLACK);

        // Calculate and draw the arrowhead
        double angle1 = bearingRad + radians(150);
        double angle2 = bearingRad - radians(150);

        int x1 = endX + arrowHeadSize * sin(angle1);
        int y1 = endY - arrowHeadSize * cos(angle1);
        int x2 = endX + arrowHeadSize * sin(angle2);
        int y2 = endY - arrowHeadSize * cos(angle2);

        epaper.fillTriangle(endX, endY, x1, y1, x2, y2, TFT_BLACK);
    }

    // --- North Pointing Arrow ---
   int northCenterX = 220;
   int northCenterY = 50;
   int northArrowLength = 20;
   int northArrowHeadSize = 8;

   int northEndX = northCenterX;
   int northEndY = northCenterY - northArrowLength;

   epaper.drawLine(northCenterX, northCenterY, northEndX, northEndY, TFT_BLACK);

   int nx1 = northEndX - northArrowHeadSize / 2;
   int ny1 = northEndY + northArrowHeadSize / 2;
   int nx2 = northEndX + northArrowHeadSize / 2;
   int ny2 = northEndY + northArrowHeadSize / 2;

   epaper.fillTriangle(northEndX, northEndY-northArrowHeadSize, nx1, ny1, nx2, ny2, TFT_BLACK);

   epaper.setTextSize(1);
   epaper.setCursor(northCenterX + 10, northEndY - northArrowHeadSize - 12);
   epaper.print("N");

    epaper.update();
#endif
}

double haversine(double lat1, double lon1, double lat2, double lon2) {
    // Radius of the Earth in kilometers
    const int R = 6371; 

    // Convert degrees to radians
    double lat1Rad = radians(lat1);
    double lon1Rad = radians(lon1);
    double lat2Rad = radians(lat2);
    double lon2Rad = radians(lon2);

    // Haversine formula components
    double dLat = lat2Rad - lat1Rad;
    double dLon = lon2Rad - lon1Rad;

    double a = sin(dLat / 2) * sin(dLat / 2) + cos(lat1Rad) * cos(lat2Rad) * sin(dLon / 2) * sin(dLon / 2);
    double c = 2 * atan2(sqrt(a), sqrt(1 - a));

    // Calculate the distance
    double distance = R * c;
    return distance; // Returns distance in km
}

// Calculates the bearing from point 1 to point 2
double calculateBearing(double lat1, double lon1, double lat2, double lon2) {
    // Convert degrees to radians
    lat1 = radians(lat1);
    lon1 = radians(lon1);
    lat2 = radians(lat2);
    lon2 = radians(lon2);

    double deltaLon = lon2 - lon1;

    double y = sin(deltaLon) * cos(lat2);
    double x = cos(lat1) * sin(lat2) - sin(lat1) * cos(lat2) * cos(deltaLon);

    double bearing = atan2(y, x);

    // Convert bearing from radians to degrees and normalize to 0-360
    bearing = degrees(bearing);
    bearing = fmod(bearing + 360.0, 360.0);

    return bearing;
}