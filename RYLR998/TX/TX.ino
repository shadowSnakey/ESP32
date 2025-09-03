#include <HardwareSerial.h>
#include <TinyGPSPlus.h>
#include "esp_pm.h"
#include "esp_wifi.h"
#include "esp_bt.h"

HardwareSerial LoRaSerial(0);
HardwareSerial gpsSerial(1);

const int LORA_RX_PIN = D7;
const int LORA_TX_PIN = D6;
#define GPS_RX_PIN GPIO_NUM_2
#define GPS_TX_PIN -1
TinyGPSPlus gps;

double Lat, Lon, Altitude, Speed, Course;
unsigned long Satellites;
String LatD, LonD;

void setup() {
  esp_wifi_stop(); 
  esp_bt_controller_disable();
  esp_pm_config_esp32_t pm_config;
  pm_config.light_sleep_enable = true;
  esp_pm_configure(&pm_config);
  
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  delay ( 100 ) ;
  LoRaSerial.begin(115200, SERIAL_8N1, LORA_RX_PIN, LORA_TX_PIN);
  delay ( 100 ) ;
  sendCmd ( "AT+ADDRESS=101" ) ;
  sendCmd ( "AT+NETWORKID=5" ) ;
  sendCmd ( "AT+BAND=865000000" ) ;
}

void loop() {
  while (gpsSerial.available() > 0) {
    if (gps.encode(gpsSerial.read())) {
  Lat = gps.location.lat();
  LatD = gps.location.rawLat().negative ? "S" : "N";
  Lon = gps.location.lng();
  LonD = gps.location.rawLng().negative ? "W" : "E";
  Satellites = gps.satellites.value();
  Altitude = gps.altitude.meters();
  Speed = gps.speed.kmph();
  Course = gps.course.deg();
  String data = (String(Lat,6) + "," + LatD + "," + String(Lon,6) + "," + LonD + "," + String(Satellites) + "," + String(Altitude) + "," + String(Speed) + "," + String(Course));
  String datalen = String ( data. length ());
  sendCmd ( "AT+SEND=102," + datalen + "," + data ) ;
    }
  }
  delay(5000);
}

void sendCmd ( String cmd ) 
{
  LoRaSerial.println ( cmd );
  delay ( 100 ) ;
}