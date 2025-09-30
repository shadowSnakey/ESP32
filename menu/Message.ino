void messageMenu (bool upPressed, bool downPressed, bool midPressed){
  if (upPressed) {
        currentMenuSelection--;
        if (currentMenuSelection < 0) {
          currentMenuSelection = numMessageSubMenuItems - 1;
        }
        drawMenu("MESSAGE", messageSubMenuItems, numMessageSubMenuItems, currentMenuSelection);
      }
      if (downPressed) {
        currentMenuSelection++;
        if (currentMenuSelection >= numMessageSubMenuItems) {
          currentMenuSelection = 0;
        }
        drawMenu("MESSAGE", messageSubMenuItems, numMessageSubMenuItems, currentMenuSelection);
      }
      if (midPressed) {
        switch (currentMenuSelection) {
          case 0: // Option '<-'
            showMainMenu();
            break;
          case 1: // Option 'a'
            currentScreenState = MESSAGE_SEND_PAGE;
            drawMessageSendPage();
            break;
          case 2: // Option 'b'
            currentScreenState = MESSAGE_INBOX_PAGE;
            drawMessageInboxPage();
            break;
        }
      }
}

void MessageSendPage(bool upPressed, bool downPressed, bool midPressed){
  if (midPressed) {
    showSubMenu(2); 
  }
}

void MessageInboxPage(bool upPressed, bool downPressed, bool midPressed){
  if (midPressed) {
    showSubMenu(2); 
  }
}

void drawMessageSendPage(){
   tft.fillScreen(BACKGROUND_COLOR);
  tft.setCursor(0, 0);
  tft.setTextColor(TFT_BLACK);
  tft.setTextFont(4);
  tft.setTextDatum(TC_DATUM);
  tft.drawString("<-", tft.width() / 2, 20);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE);
  tft.setTextFont(4);
  tft.drawString("SEND", tft.width() / 2, tft.height() / 2);
}

void drawMessageInboxPage(){
   tft.fillScreen(BACKGROUND_COLOR);
  tft.setCursor(0, 0);
  tft.setTextColor(TFT_BLACK);
  tft.setTextFont(4);
  tft.setTextDatum(TC_DATUM);
  tft.drawString("<-", tft.width() / 2, 20);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(TFT_WHITE);
  tft.setTextFont(4);
  tft.drawString("INBOX", tft.width() / 2, tft.height() / 2);
}