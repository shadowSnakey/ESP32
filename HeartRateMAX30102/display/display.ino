#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"
#include "TFT_eSPI.h"

MAX30105 particleSensor;

EPaper epaper;

#define I2C_SDA GPIO_NUM_7
#define I2C_SCL GPIO_NUM_5

unsigned long lastDisplayUpdate = 0;
const long updateInterval = 5000; 

const byte RATE_SIZE = 4; //Increase this for more averaging. 4 is good.
byte rates[RATE_SIZE]; //Array of heart rates
byte rateSpot = 0;
long lastBeat = 0; //Time at which the last beat occurred

float beatsPerMinute;
int beatAvg;

void setup()
{
  Wire.begin(I2C_SDA, I2C_SCL);
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) //Use default I2C port, 400kHz speed
  {
    while (1);
  }
  particleSensor.setup(); //Configure sensor with default settings
  particleSensor.setPulseAmplitudeRed(0x0A); //Turn Red LED to low to indicate sensor is running
  particleSensor.setPulseAmplitudeGreen(0); //Turn off Green LED

  epaper.begin();
  epaper.fillScreen(TFT_WHITE);
  epaper.setRotation(1);
}

void loop()
{
  long irValue = particleSensor.getIR();
  if (checkForBeat(irValue) == true)
  {
    //We sensed a beat!
    long delta = millis() - lastBeat;
    lastBeat = millis();

    beatsPerMinute = 60 / (delta / 1000.0);

    if (beatsPerMinute < 255 && beatsPerMinute > 20)
    {
      rates[rateSpot++] = (byte)beatsPerMinute; //Store this reading in the array
      rateSpot %= RATE_SIZE; //Wrap variable

      //Take average of readings
      beatAvg = 0;
      for (byte x = 0 ; x < RATE_SIZE ; x++)
        beatAvg += rates[x];
      beatAvg /= RATE_SIZE;
    }
  }

  // Check if it's time to update the display
  if (millis() - lastDisplayUpdate > updateInterval) {
    epaper.fillScreen(TFT_WHITE);
    epaper.setCursor(10, 10);
    epaper.print("IR = ");
    epaper.println(irValue);

    epaper.setCursor(10, 20);
    epaper.print("BPM = ");
    epaper.println(beatsPerMinute);

    epaper.setCursor(10, 30);
    epaper.print("Avg BPM = ");
    epaper.println(beatAvg);
    epaper.update();
    
    lastDisplayUpdate = millis(); // Reset the timer
  }
}


