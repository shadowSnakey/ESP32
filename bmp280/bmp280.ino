#include <Wire.h>
#include <Adafruit_BMP280.h>

// Define the pins you are using
#define VCC_PIN D7
#define SCL_PIN D8
#define SDA_PIN D9

float initial_pressure;
struct PressureData {
  unsigned long timestamp;
  float pressure_hPa;
};
const int historySize = 12;
PressureData pressureHistory[historySize];
int currentIndex = 0; // Tracks the current position in the array
unsigned long lastReadTime = 0;
const unsigned long readInterval = 15 * 60 * 1000; // 15 minutes in milliseconds

// Create the BMP280 sensor object, passing the I2C object in the constructor
Adafruit_BMP280 bmp(&Wire);

void setup() {
  Serial.begin(115200);
  while (!Serial);

  // Configure and turn on the VCC pin to power the sensor
  pinMode(VCC_PIN, OUTPUT);
  digitalWrite(VCC_PIN, HIGH);
  delay(100); // Give the sensor a moment to power up

  // Initialize the I2C bus with the custom SDA and SCL pins
  Wire.begin(SDA_PIN, SCL_PIN);

  // Initialize the BMP280
  if (!bmp.begin(0x76)) { // Pass the I2C address here
    Serial.println("Could not find a valid BMP280 sensor, check wiring!");
    while (1);
  }

  // Set up oversampling and filter settings (optional, but recommended)
  bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                  Adafruit_BMP280::SAMPLING_X2,
                  Adafruit_BMP280::SAMPLING_X16,
                  Adafruit_BMP280::FILTER_X16,
                  Adafruit_BMP280::STANDBY_MS_500);

  initial_pressure = bmp.readPressure() / 100;               
}

void loop() {
  float relative_altitude = bmp.readAltitude(initial_pressure);

  if (millis() - lastReadTime >= readInterval) {
    takeReading();
    predictRain();
  }

  Serial.print("Relative Altitude = ");
  Serial.print(relative_altitude);
  Serial.println(" m");
  
  delay(1000);
  // Read and print temperature
  Serial.print("Temperature = ");
  Serial.print(bmp.readTemperature());
  Serial.println(" *C");

  // Read and print pressure
  Serial.print("Pressure = ");
  Serial.print(bmp.readPressure() / 100);
  Serial.println(" hPa");

  Serial.println();
  delay(2000); // Wait for 2 seconds
}

void takeReading() {
  // Store the current pressure and time in the array
  pressureHistory[currentIndex].timestamp = millis();
  pressureHistory[currentIndex].pressure_hPa = bmp.readPressure() / 100.0F;

  // Move to the next index, wrapping around to the start of the array
  currentIndex = (currentIndex + 1) % historySize;
  lastReadTime = millis();
}

void predictRain() {
  // If the array is not yet full, there's not enough data to predict
  if (currentIndex < historySize && millis() < readInterval * historySize) {
    Serial.println("Gathering more data for a prediction...");
    return;
  }

  float mostRecentPressure;
  
  // Get the most recent pressure reading
  if (currentIndex == 0) {
    // If the index has wrapped around, the most recent reading is at the end of the array
    mostRecentPressure = pressureHistory[historySize - 1].pressure_hPa;
  } else {
    // Otherwise, it's the element before the current index
    mostRecentPressure = pressureHistory[currentIndex - 1].pressure_hPa;
  }

  // Calculate the average of all historical pressure readings in the array
  float sumPressure = 0;
  for (int i = 0; i < historySize; i++) {
    sumPressure += pressureHistory[i].pressure_hPa;
  }
  float averagePressure = sumPressure / historySize;

  Serial.print("Most Recent Pressure: ");
  Serial.print(mostRecentPressure);
  Serial.print(" hPa | Average Pressure: ");
  Serial.print(averagePressure);
  Serial.println(" hPa");

  // Determine the trend and make a prediction
  float pressureChange = mostRecentPressure - averagePressure;

  if (pressureChange < -0.5) { // A rapid drop of more than 0.5 hPa
    Serial.println("Rainfall Prediction: High likelihood of rain or a storm. 🌧️");
  } else if (pressureChange < -0.1) { // A slow, steady drop
    Serial.println("Rainfall Prediction: Increased chance of rain. 🌦️");
  } else if (pressureChange > 0.5) { // A rapid increase in pressure
    Serial.println("Rainfall Prediction: Fair weather likely. ☀️");
  } else {
    // Pressure is relatively stable
    Serial.println("Rainfall Prediction: Little to no change in weather. ☁️");
  }
}