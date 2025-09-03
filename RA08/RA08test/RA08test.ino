#include <HardwareSerial.h>
HardwareSerial SerialLora(1); 

void setup() {
  Serial.begin(115200);
  pinMode(D5, OUTPUT);
  digitalWrite(D5, HIGH);
  SerialLora.begin(9600, SERIAL_8N1, D7, D6);
  delay(2000);
  while(SerialLora.available()) {
    Serial.write(SerialLora.read());
  }
}

void loop() {
   while (SerialLora.available()) {
    Serial.write(SerialLora.read());
  }
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();

    if (command.length() > 0) {
      Serial.println(command);
      SerialLora.print(command);
      SerialLora.print("\n");
    }
  }
}
