#include <TinyGPSPlus.h>

TinyGPSPlus gps;
#define gpsSerial Serial2
#define GPS_RX_PIN GPIO_NUM_4
#define GPS_TX_PIN -1

void GnssSetup(){
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
}

void locationMenu (bool upPressed, bool downPressed, bool midPressed){
  if (upPressed) {
        currentMenuSelection--;
        if (currentMenuSelection < 0) {
          currentMenuSelection = numLocationSubMenuItems - 1;
        }
        drawMenu("LOCATION", locationSubMenuItems, numLocationSubMenuItems, currentMenuSelection);
      }
      if (downPressed) {
        currentMenuSelection++;
        if (currentMenuSelection >= numLocationSubMenuItems) {
          currentMenuSelection = 0;
        }
        drawMenu("LOCATION", locationSubMenuItems, numLocationSubMenuItems, currentMenuSelection);
      }
      if (midPressed) {
        switch (currentMenuSelection) {
          case 0: // Option '<-'
            showMainMenu();
            break;
          case 1: // Option 'LOCATION_DETAILS_PAGE'
            currentScreenState = LOCATION_DETAILS_PAGE;
            drawLocationDetailsPage();
            break;
          case 2: // Option 'LOCATION_TRACK_PAGE'
            currentScreenState = LOCATION_TRACK_PAGE;
            drawLocationTrackPage();
            break;
        }
      }
}

void locationDetailsPage(bool upPressed, bool downPressed, bool midPressed){
  if (midPressed) {
    showSubMenu(0); 
  }
}

void locationTrackPage(bool upPressed, bool downPressed, bool midPressed){
  if (midPressed) {
    showSubMenu(0); 
  }
}

void drawLocationDetailsPage() {
  tft.fillScreen(BACKGROUND_COLOR);
  tft.setCursor(0, 0);
  tft.setTextColor(TFT_BLACK);
  tft.setTextFont(4);
  tft.setTextDatum(TC_DATUM);
  tft.drawString("<-", tft.width() / 2, 20);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(TFT_WHITE);
  tft.setTextFont(2);
  tft.drawString("Latitude:  "+String(gps.location.lat(), 6)+String(gps.location.rawLat().negative ? "S" : "N"),20,60,2);
  tft.drawString("Longitude:  "+String(gps.location.lng(), 6)+String(gps.location.rawLng().negative ? "W" : "E"),20,80,2);
  tft.drawString("Satellites:  "+gps.satellites.value(),20,100,2);
  tft.drawString("Altitude:  "+String(gps.altitude.meters())+" m",20,120,2);
  tft.drawString("Date: "+String(gps.date.day())+"-"+String(gps.date.month())+"-"+String(gps.date.year()),20,140,2);
  tft.drawString("Time: "+String(gps.time.hour())+" : "+String(gps.time.minute())+" : "+String(gps.time.second()),20,160,2);
}

void drawLocationTrackPage() {
  tft.fillScreen(BACKGROUND_COLOR);
  tft.setCursor(0, 0);
  tft.setTextColor(TFT_BLACK);
  tft.setTextFont(4);
  tft.setTextDatum(TC_DATUM);
  tft.drawString("<-", tft.width() / 2, 20);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE);
  tft.setTextFont(4);
  tft.drawString("TRACK", tft.width() / 2, tft.height() / 2);
}