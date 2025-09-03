#include <TinyGPSPlus.h>
#include <WiFi.h>
#include <WebServer.h>

// GPS Definitions
TinyGPSPlus gps;
#define gpsSerial Serial1
#define GPS_RX_PIN GPIO_NUM_2 // GPIO21 for RX from GPS module (TX on GPS to RX on ESP32)
#define GPS_TX_PIN -1         // Not used for TX in this setup, or assign a pin if needed for bi-directional communication

// WiFi Hotspot Definitions
const char* ssid = "star";
const char* password = "12345678"; // Choose a strong password

// Web Server Definitions
WebServer server(80); // Web server on port 80

// Global variables to store GPS data for web display
float currentLatitude = 0.0;
float currentLongitude = 0.0;
bool currentFixQuality = false;
int currentSatellites = 0;
float currentAltitude = 0.0;
float currentSpeed = 0.0;
float currentCourse = 0.0;
int currentDay = 0;
int currentMonth = 0;
int currentYear = 0;
int currentHour = 0;
int currentMinute = 0;
int currentSecond = 0;

void setup() {
  Serial.begin(115200);
  // Initialize GPS serial with specified RX pin. TX pin is -1 as we are only receiving.
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  Serial.println("Waiting for GPS fix and satellites...");

  // Start WiFi Hotspot
  Serial.print("Setting up Wi-Fi Access Point: ");
  Serial.print(ssid);
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print(" AP IP address: ");
  Serial.println(IP);

  // Set up Web Server Routes
  server.on("/", handleRoot); // Handle requests to the root URL "/"
  server.on("/gps_data", handleGpsData); // Handle requests to "/gps_data" for raw data

  server.begin(); // Start the web server
  Serial.println("HTTP server started.");
}

void loop() {
  // GPS data processing
  while (gpsSerial.available() > 0) {
    if (gps.encode(gpsSerial.read())) {
      displayLocationInfo(); // Display on Serial monitor
      updateGlobalGPSData(); // Update global variables for web display
    }
  }

  // Check for GPS detection issues
  if (millis() > 5000 && gps.charsProcessed() < 10) {
    Serial.println(F("No GPS detected: check wiring or try another GPS module."));
    // You might want to remove 'while(true)' for an AP, so it continues serving the page
    // Even if GPS is not working. Or provide a specific error page.
    // For now, let's keep it running to allow Web server to respond.
  }

  // Handle incoming HTTP client requests
  server.handleClient();

  delay(100); // Short delay to allow other tasks to run
}

void updateGlobalGPSData() {
  currentLatitude = gps.location.lat();
  currentLongitude = gps.location.lng();
  currentFixQuality = gps.location.isValid();
  currentSatellites = gps.satellites.value();
  currentAltitude = gps.altitude.meters();
  currentSpeed = gps.speed.kmph();
  currentCourse = gps.course.deg();

  if (gps.date.isValid()) {
    currentDay = gps.date.day();
    currentMonth = gps.date.month();
    currentYear = gps.date.year();
  } else {
    currentDay = 0; currentMonth = 0; currentYear = 0;
  }

  if (gps.time.isValid()) {
    currentHour = gps.time.hour();
    currentMinute = gps.time.minute();
    currentSecond = gps.time.second();
  } else {
    currentHour = 0; currentMinute = 0; currentSecond = 0;
  }
}


void displayLocationInfo() {
  Serial.println(F("-------------------------------------"));
  Serial.println("\n Location Info:");

  Serial.print("Latitude:  ");
  Serial.print(gps.location.lat(), 6);
  Serial.print(" ");
  Serial.println(gps.location.rawLat().negative ? "S" : "N");

  Serial.print("Longitude: ");
  Serial.print(gps.location.lng(), 6);
  Serial.print(" ");
  Serial.println(gps.location.rawLng().negative ? "W" : "E");

  Serial.print("Fix Quality: ");
  Serial.println(gps.location.isValid() ? "Valid" : "Invalid");

  Serial.print("Satellites: ");
  Serial.println(gps.satellites.value());

  Serial.print("Altitude:   ");
  Serial.print(gps.altitude.meters());
  Serial.println(" m");

  Serial.print("Speed:      ");
  Serial.print(gps.speed.kmph());
  Serial.println(" km/h");

  Serial.print("Course:     ");
  Serial.print(gps.course.deg());
  Serial.println("°");

  Serial.print("Date:       ");
  if (gps.date.isValid()) {
    Serial.printf("%02d/%02d/%04d\n", gps.date.day(), gps.date.month(), gps.date.year());
  } else {
    Serial.println("Invalid");
  }

  Serial.print("Time (UTC): ");
  if (gps.time.isValid()) {
    Serial.printf("%02d:%02d:%02d\n", gps.time.hour(), gps.time.minute(), gps.time.second());
  } else {
    Serial.println("Invalid");
  }

  Serial.println(F("-------------------------------------"));
}

void handleRoot() {
  String html = "<html><head><meta http-equiv='refresh' content='5'>"; // Auto-refresh every 5 seconds
  html += "<title>ESP32 GPS Data</title>";
  html += "<style>";
  html += "body { font-family: Arial, sans-serif; background-color: #f4f4f4; margin: 20px; }";
  html += "h1 { color: #333; text-align: center; }";
  html += ".container { background-color: #fff; padding: 20px; border-radius: 8px; box-shadow: 0 0 10px rgba(0, 0, 0, 0.1); max-width: 600px; margin: 20px auto; }";
  html += "p { margin: 10px 0; font-size: 1.1em; }";
  html += "strong { color: #555; display: inline-block; width: 120px; }";
  html += ".valid { color: green; font-weight: bold; }";
  html += ".invalid { color: red; font-weight: bold; }";
  html += ".button-container { text-align: center; margin-top: 20px; }"; // Added for button styling
  html += ".google-maps-button {";
  html += "  display: inline-block;";
  html += "  padding: 10px 20px;";
  html += "  background-color: #4285F4;"; // Google blue
  html += "  color: white;";
  html += "  text-decoration: none;";
  html += "  border-radius: 5px;";
  html += "  font-weight: bold;";
  html += "  transition: background-color 0.3s ease;";
  html += "}";
  html += ".google-maps-button:hover { background-color: #357ae8; }";
  html += "</style></head><body>";
  html += "<div class='container'>";
  html += "<h1>ESP32 GPS Information</h1>";

  html += "<p><strong>Latitude:</strong> " + String(currentLatitude, 6) + " " + (gps.location.rawLat().negative ? "S" : "N") + "</p>";
  html += "<p><strong>Longitude:</strong> " + String(currentLongitude, 6) + " " + (gps.location.rawLng().negative ? "W" : "E") + "</p>";
  html += "<p><strong>Fix Quality:</strong> <span class='" + (currentFixQuality ? String("valid") : String("invalid")) + "'>" + (currentFixQuality ? String("Valid") : String("Invalid")) + "</span></p>";
  html += "<p><strong>Satellites:</strong> " + String(currentSatellites) + "</p>";
  html += "<p><strong>Altitude:</strong> " + String(currentAltitude, 2) + " m</p>";
  html += "<p><strong>Speed:</strong> " + String(currentSpeed, 2) + " km/h</p>";
  html += "<p><strong>Course:</strong> " + String(currentCourse, 2) + "°</p>";

  html += "<p><strong>Date:</strong> ";
  if (currentDay != 0) {
    html += String(currentDay < 10 ? "0" : "") + String(currentDay) + "/" +
            String(currentMonth < 10 ? "0" : "") + String(currentMonth) + "/" +
            String(currentYear);
  } else {
    html += "Invalid";
  }
  html += "</p>";

  html += "<p><strong>Time (UTC):</strong> ";
  if (currentHour != 0 || currentMinute != 0 || currentSecond != 0 || gps.time.isValid()) { // better check if time is valid
    html += String(currentHour < 10 ? "0" : "") + String(currentHour) + ":" +
            String(currentMinute < 10 ? "0" : "") + String(currentMinute) + ":" +
            String(currentSecond < 10 ? "0" : "") + String(currentSecond);
  } else {
    html += "Invalid";
  }
  html += "</p>";

  // Add the Google Maps link
  // Only show the link if location data is valid
  if (currentFixQuality) {
    String googleMapsUrl = "https://www.google.com/maps/search/?api=1&query=";
    googleMapsUrl += String(currentLatitude, 6);
    googleMapsUrl += ",";
    googleMapsUrl += String(currentLongitude, 6);

    html += "<div class='button-container'>";
    html += "<a href='" + googleMapsUrl + "' target='_blank' class='google-maps-button'>Open in Google Maps</a>";
    html += "</div>";
  } else {
    html += "<p style='text-align: center; color: grey;'>Location not available for mapping.</p>";
  }


  html += "</div></body></html>";
  server.send(200, "text/html", html);
}

void handleGpsData() {
  String json = "{";
  json += "\"latitude\": " + String(currentLatitude, 6) + ",";
  json += "\"longitude\": " + String(currentLongitude, 6) + ",";
  json += "\"fix_quality\": \"" + (currentFixQuality ? String("Valid") : String("Invalid")) + "\",";
  json += "\"satellites\": " + String(currentSatellites) + ",";
  json += "\"altitude_meters\": " + String(currentAltitude, 2) + ",";
  json += "\"speed_kmph\": " + String(currentSpeed, 2) + ",";
  json += "\"course_degrees\": " + String(currentCourse, 2) + ",";
  json += "\"date\": \"" + (currentDay != 0 ? (String(currentDay < 10 ? "0" : "") + String(currentDay) + "/" + String(currentMonth < 10 ? "0" : "") + String(currentMonth) + "/" + String(currentYear)) : "Invalid") + "\",";
  json += "\"time_utc\": \"" + (currentHour != 0 || currentMinute != 0 || currentSecond != 0 || gps.time.isValid() ? (String(currentHour < 10 ? "0" : "") + String(currentHour) + ":" + String(currentMinute < 10 ? "0" : "") + String(currentMinute) + ":" + String(currentSecond < 10 ? "0" : "") + String(currentSecond)) : "Invalid") + "\"";
  json += "}";
  server.send(200, "application/json", json);
}