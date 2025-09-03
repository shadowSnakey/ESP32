#include "TFT_eSPI.h"

EPaper epaper;

void setup()
{
    epaper.begin();
    epaper.setRotation(0);
    epaper.setTextColor(TFT_BLACK);
    epaper.setTextSize(2);

    epaper.fillScreen(TFT_WHITE);
    epaper.drawString("Hi",10,10);
    epaper.update();
    delay(5000);

    epaper.drawString("Hello",10,40);
    epaper.update();
}

void loop()
{
}