#include <TinyGPSPlus.h>
#include <TFT_eSPI.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_PN532.h>


TinyGPSPlus gps;
TFT_eSPI tft = TFT_eSPI();
const int CLEAR_WIDTH = 230; 
const int CLEAR_HEIGHT = 16;
const int BACKGROUND_COLOR = TFT_BLACK; 

//GNSS
#define gpsSerial Serial2
#define GPS_RX_PIN GPIO_NUM_4
#define GPS_TX_PIN -1
//SWITCH
const int buttonPins[] = {D2, D1, D0};
const int NUM_BUTTONS = 3;
const unsigned long DEBOUNCE_DELAY = 50;
int lastButtonStates[NUM_BUTTONS];
unsigned long lastDebounceTimes[NUM_BUTTONS];
int currentButtonStates[NUM_BUTTONS];
//CARD
#define SCK  D6
#define MOSI D7
#define MISO D4
#define SS   GPIO_NUM_6
Adafruit_PN532 nfc(SS);

void setup() {
  //GNSS
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  //TFT
  tft.init();
  pinMode(D5, OUTPUT);
  digitalWrite(D5, HIGH);
  delay(100);
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);
  //SWITCH
   for (int i = 0; i < NUM_BUTTONS; i++) {
    pinMode(buttonPins[i], INPUT);
    lastButtonStates[i] = LOW; // Initialize states
    currentButtonStates[i] = LOW;
    lastDebounceTimes[i] = 0;
  }
  //CARD
  SPI.begin(SCK, MISO, MOSI, SS);
  nfc.begin();
  nfc.SAMConfig();
}

void loop() {
  //GNSS
  GNSSDisplay();
  //CARD
  CardDisplay();
  //SWITCH
  SwitchDisplay();
}

void GNSSDisplay() {
  tft.drawString("Latitude:  "+String(gps.location.lat(), 6)+String(gps.location.rawLat().negative ? "S" : "N"),10,10,2);
  tft.drawString("Longitude:  "+String(gps.location.lng(), 6)+String(gps.location.rawLng().negative ? "W" : "E"),10,30,2);
  tft.drawString("Satellites:  "+gps.satellites.value(),10,50,2);
  tft.drawString("Altitude:  "+String(gps.altitude.meters())+" m",10,70,2);
  tft.drawString("Date: "+String(gps.date.day())+"-"+String(gps.date.month())+"-"+String(gps.date.year()),10,90,2);
  tft.drawString("Time: "+String(gps.time.hour())+" : "+String(gps.time.minute())+" : "+String(gps.time.second()),10,110,2);
}

void SwitchDisplay(){
  for (int i = 0; i < NUM_BUTTONS; i++) {
    int reading = digitalRead(buttonPins[i]);

    // Check for state change
    if (reading != lastButtonStates[i]) {
      lastDebounceTimes[i] = millis();
    }

    // Debounce logic
    if ((millis() - lastDebounceTimes[i]) > DEBOUNCE_DELAY) {
      if (reading != currentButtonStates[i]) {
        currentButtonStates[i] = reading;
        if (currentButtonStates[i] == HIGH) {
          tft.fillRect(10, 170, CLEAR_WIDTH, CLEAR_HEIGHT, BACKGROUND_COLOR);
          // Print which button was pressed
          if (i == 0) {
            tft.drawString("MID button pressed!",10,170,2);
          } else if (i == 1) {
            tft.drawString("UP button pressed!",10,170,2);
          } else if (i == 2) {
            tft.drawString("DOWN button pressed!",10,170,2);
          }
        }
      }
    }
    lastButtonStates[i] = reading;
  }
}

void CardDisplay(){
  uint8_t success;
  uint8_t uid[] = { 0, 0, 0, 0, 0, 0, 0 };
  uint8_t uidLength;
  success = nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength);
  if (success) {
    tft.fillRect(10, 130, CLEAR_WIDTH, CLEAR_HEIGHT, BACKGROUND_COLOR);
    tft.drawString("UID Length: "+String(uidLength, DEC)+" bytes",10,130,2);
    String uidString = "UID: ";
  for (uint8_t i = 0; i < uidLength; i++) {
      if (uid[i] < 0x10) {
      uidString += "0";
      }
    uidString += String(uid[i], HEX);
    uidString += " ";
    }
  uidString.toUpperCase(); 
  tft.fillRect(10, 150, CLEAR_WIDTH, CLEAR_HEIGHT, BACKGROUND_COLOR);
  tft.drawString(uidString, 10, 150, 2);
  } else {
    tft.drawString("Card not found...",10,130,2);
  }
}