#include <Wire.h>
#include <Adafruit_BMP280.h>
#include "TFT_eSPI.h"

#ifdef EPAPER_ENABLE
EPaper epaper;
#endif

//BMP
#define BMP_VCC_PIN D7
#define BMP_SCL_PIN D8
#define BMP_SDA_PIN D9

Adafruit_BMP280 bmp(&Wire);

void setup() {

  pinMode(BMP_VCC_PIN, OUTPUT);
  digitalWrite(BMP_VCC_PIN, HIGH);
  delay(100);
  Wire.begin(BMP_SDA_PIN, BMP_SCL_PIN);
  if (!bmp.begin(0x76)) {
    while (1);
  }
  bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                  Adafruit_BMP280::SAMPLING_X2,
                  Adafruit_BMP280::SAMPLING_X16,
                  Adafruit_BMP280::FILTER_X16,
                  Adafruit_BMP280::STANDBY_MS_500);

  #ifdef EPAPER_ENABLE
  epaper.begin();
  epaper.fillScreen(TFT_WHITE);
  epaper.setRotation(1);                
  #endif              
}

void loop() {
  displayAll();
  delay(5000);
}

void displayAll() {
  #ifdef EPAPER_ENABLE
  epaper.fillScreen(TFT_WHITE);
  epaper.setTextSize(2);
  epaper.setCursor(10, 10);
  epaper.print("P : ");
  epaper.println(bmp.readPressure() / 100);
  epaper.setCursor(10, 30);
  epaper.print("T : ");
  epaper.println(bmp.readTemperature());
  epaper.update();
  #endif
}