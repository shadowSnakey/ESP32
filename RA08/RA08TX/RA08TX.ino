#include <HardwareSerial.h>

// Define the Serial port connected to RA-08H
// For Xiao ESP32C6, use Serial1 or Serial2 for external modules.
// UART1 TX pin: GPIO17, RX pin: GPIO18
HardwareSerial LoRaSerial(1); // Use UART1

// LoRaWAN parameters (OTAA example - replace with your actual values)
// Get these from your LoRaWAN Network Server (e.g., The Things Stack)
const char* DEVEUI = "D896E0FF00000240"; // Replace with your Device EUI
const char* APPEUI = "D896E0E000005203"; // Replace with your Application EUI
const char* APPKEY = "077EE45C6E4564D96D76AE55AFD3AA89"; // Replace with your Application Key

unsigned long lastSendTime = 0;
const long sendInterval = 10000; // Send every 10 seconds

void setup() {
  // Initialize USB Serial for debugging (monitor on PC)
  Serial.begin(115200);
  pinMode(D5, OUTPUT);
  digitalWrite(D5, HIGH);
  while (!Serial);
  Serial.println("ESP32C6 LoRa Transmitter - RA-08H");

  // Initialize HardwareSerial for RA-08H communication
  LoRaSerial.begin(9600, SERIAL_8N1, D7, D6);
  delay(100); // Give some time for the module to start

  Serial.println("Configuring RA-08H...");

  // Send AT commands to configure the RA-08H
  // You might want to add error checking for "OK" responses

  // 1. Reset module (optional, good for fresh start)
  // sendATCommand("AT+IREBOOT=0");
  // delay(5000); // Wait for reboot

  // 2. Set LoRaWAN Join Mode to OTAA
  sendATCommand("AT+CJOINMODE=0");

  // 3. Set Device EUI
  char cmd[50];
  sprintf(cmd, "AT+CDEVEUI=%s", DEVEUI);
  sendATCommand(cmd);

  // 4. Set Application EUI
  sprintf(cmd, "AT+CAPPEUI=%s", APPEUI);
  sendATCommand(cmd);

  // 5. Set Application Key
  sprintf(cmd, "AT+CAPPKEY=%s", APPKEY);
  sendATCommand(cmd);

  // 6. Set Class Type (Class A is most common for battery-powered nodes)
  sendATCommand("AT+CCLASS=0");

  // 7. Set Frequency Band Mask (IMPORTANT: Verify this mask for 865-867 MHz from RA-08H docs)
  // This is a placeholder; you MUST find the correct mask for the Indian 865-867MHz band.
  // The provided AT command document does not explicitly list masks for all regions.
  // For EU868, masks like 0002 or 0004 might be used. For India, it needs specific verification.
  // If the RA-08H firmware is generic, it might rely on the Network Server to manage channels
  // within the enabled band.
  sendATCommand("AT+CFREQBANDMASK=0001"); // Placeholder, check documentation for 865-867 MHz

  // 8. Set message confirm type (0 = unconfirmed, 1 = confirmed)
  sendATCommand("AT+CCONFIRM=0");

  // 9. Save configuration
  sendATCommand("AT+CSAVE");
  delay(1000); // Give time for save

  Serial.println("RA-08H configuration complete. Attempting to join LoRaWAN network...");
  // 10. Join LoRaWAN network (1=OTAA, 0=auto-join on power up, 8=max retries, 8=join interval in seconds)
  sendATCommand("AT+CJOIN=1,0,8,8");
  // The module will try to join. Monitor serial output for "+CJOIN:OK" or "+CJOIN:Failed"
}

void loop() {
  // Read and print any incoming data from RA-08H (e.g., join status, RX data)
  while (LoRaSerial.available()) {
    Serial.write(LoRaSerial.read());
  }

  // Check if it's time to send a message
  if (millis() - lastSendTime >= sendInterval) {
    lastSendTime = millis();
    
    // Check join status before sending
    String joinStatus = sendATCommand("AT+CJOIN?");
    if (joinStatus.indexOf("+CJOIN:OK") != -1) {
      Serial.println("\nModule is joined. Sending message...");
      
      String message = "Hello LoRa from ESP32C6!";
      // AT+DTRX=[confirm],[nbtrials],<Length>,<Payload>
      // 0 for unconfirmed, 1 for confirmed. Here using 0 (unconfirmed), 1 retry.
      // Payload is hexadecimal representation of your message.
      String hexPayload = stringToHex(message);
      char sendCmd[100];
      sprintf(sendCmd, "AT+DTRX=0,1,%d,%s", hexPayload.length() / 2, hexPayload.c_str());
      sendATCommand(sendCmd);
    } else {
      Serial.println("\nModule not joined yet. Re-attempting join...");
      sendATCommand("AT+CJOIN=1,0,8,8"); // Try joining again
    }
  }
}

// Function to send AT command and print response
String sendATCommand(const char* command) {
  Serial.print("Sending: ");
  Serial.println(command);
  LoRaSerial.println(command);

  String response = "";
  unsigned long timeout = millis();
  while (millis() - timeout < 5000) { // 5 second timeout for response
    if (LoRaSerial.available()) {
      char c = LoRaSerial.read();
      response += c;
      if (response.endsWith("OK\r\n") || response.endsWith("ERROR\r\n") || response.endsWith("\r\n+CJOIN:OK\r\n") || response.endsWith("\r\n+CJOIN:Failed\r\n")) {
        break; // End of response detected
      }
    }
  }
  Serial.print("Response: ");
  Serial.print(response);
  return response;
}

// Helper function to convert String to Hexadecimal String
String stringToHex(const String &s) {
  String hexString = "";
  for (int i = 0; i < s.length(); i++) {
    char c = s.charAt(i);
    char buf[3];
    sprintf(buf, "%02X", c);
    hexString += buf;
  }
  return hexString;
}