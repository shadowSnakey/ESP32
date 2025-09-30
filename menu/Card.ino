#include <Wire.h>
#include <Adafruit_PN532.h>

#define SCK  D6
#define MOSI D7
#define MISO D4
#define SS   GPIO_NUM_6

Adafruit_PN532 nfc(SS);
const int CLEAR_WIDTH = 230; 
const int CLEAR_HEIGHT = 16;

void cardSetup(){
  SPI.begin(SCK, MISO, MOSI, SS);
  nfc.begin();
  nfc.SAMConfig();
  delay(100);
}

void cardMenu(bool upPressed, bool downPressed, bool midPressed){
  if (upPressed) {
        currentMenuSelection--;
        if (currentMenuSelection < 0) {
          currentMenuSelection = numCardSubMenuItems - 1;
        }
        drawMenu("CARD", cardSubMenuItems, numCardSubMenuItems, currentMenuSelection);
      }
      if (downPressed) {
        currentMenuSelection++;
        if (currentMenuSelection >= numCardSubMenuItems) {
          currentMenuSelection = 0;
        }
        drawMenu("CARD", cardSubMenuItems, numCardSubMenuItems, currentMenuSelection);
      }
      if (midPressed) {
        switch (currentMenuSelection) {
          case 0: // Option '<-'
            showMainMenu();
            break;
          case 1: // Option 'CARD_READ_PAGE'
            currentScreenState = CARD_READ_PAGE;
            drawCardReadPage();
            break;
          case 2: // Option 'CARD_WRITE_PAGE'
            currentScreenState = CARD_WRITE_PAGE;
            drawCardWritePage();
            break;
          case 3: // Option 'CARD_EMULATE_PAGE'
            currentScreenState = CARD_EMULATE_PAGE;
            drawCardEmulatePage();
            break;
        }
      }
}

void CardReadPage(bool upPressed, bool downPressed, bool midPressed){
  if (midPressed) {
    showSubMenu(1); 
  }
}

void CardWritePage(bool upPressed, bool downPressed, bool midPressed){
  if (midPressed) {
    showSubMenu(1); 
  }
}

void CardEmulatePage(bool upPressed, bool downPressed, bool midPressed){
  if (midPressed) {
    showSubMenu(1); 
  }
}

void drawCardReadPage() {
  tft.fillScreen(BACKGROUND_COLOR);
  tft.setCursor(0, 0);
  tft.setTextColor(TFT_BLACK);
  tft.setTextFont(4);
  tft.setTextDatum(TC_DATUM);
  tft.drawString("<-", tft.width() / 2, 20);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(TFT_WHITE);
  tft.setTextFont(2);

  uint8_t success;
  uint8_t uid[] = { 0, 0, 0, 0, 0, 0, 0 };
  uint8_t uidLength;
  success = nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength);
  if (success) {
    tft.fillRect(10, 130, CLEAR_WIDTH, CLEAR_HEIGHT, BACKGROUND_COLOR);
    tft.drawString("UID Length: "+String(uidLength, DEC)+" bytes",20,130,2);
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
  tft.drawString(uidString, 20, 150, 2);
  } else {
    tft.drawString("Card not found...",20,130,2);
  }
}

void drawCardWritePage() {
  tft.fillScreen(BACKGROUND_COLOR);
  tft.setCursor(0, 0);
  tft.setTextColor(TFT_BLACK);
  tft.setTextFont(4);
  tft.setTextDatum(TC_DATUM);
  tft.drawString("<-", tft.width() / 2, 20);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE);
  tft.setTextFont(4);
  tft.drawString("WRITE", tft.width() / 2, tft.height() / 2);
}

void drawCardEmulatePage() {
  tft.fillScreen(BACKGROUND_COLOR);
  tft.setCursor(0, 0);
  tft.setTextColor(TFT_BLACK);
  tft.setTextFont(4);
  tft.setTextDatum(TC_DATUM);
  tft.drawString("<-", tft.width() / 2, 20);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE);
  tft.setTextFont(4);
  tft.drawString("EMULATE", tft.width() / 2, tft.height() / 2);
}