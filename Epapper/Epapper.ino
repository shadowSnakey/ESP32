#include "TFT_eSPI.h"
#include "image.h"

#ifdef EPAPER_ENABLE // Only compile this code if the EPAPER_ENABLE is defined in User_Setup.h
EPaper epaper;
#endif

void setup()
{
#ifdef EPAPER_ENABLE
    epaper.begin();
    epaper.fillScreen(TFT_WHITE);
    epaper.setRotation(2);
    epaper.pushImage(10
    , 0, myImage_width, myImage_height, (uint16_t*)myImage_data);

    epaper.update();

#endif
}

void loop()
{
    // put your main code here, to run repeatedly:
}
