#include <HardwareSerial.h>

// Define the Serial port connected to RA-08H
// For Xiao ESP32C6, use Serial1 or Serial2 for external modules.
// UART1 TX pin: GPIO17, RX pin: GPIO18
HardwareSerial LoRaSerial(1); // Use UART1

// LoRaWAN parameters (OTAA example - replace with your actual values)
// These should match the network parameters of your transmitter or LoRaWAN setup.
const char* DEVEUI = "D896E0FF00000241"; // Use a different DevEUI for the receiver
const char* APPEUI = "D896E0E000005203"; // Same AppEUI as transmitter
const char* APPKEY = "077EE45C6E4564D96D76AE55AFD3AA89"; // Same AppKey as transmitter

void setup() {
  // Initialize USB Serial for debugging (monitor on PC)
  Serial.begin(115200);
  pinMode(D5, OUTPUT);
  digitalWrite(D5, HIGH);
  while (!Serial);
  Serial.println("ESP32C6 LoRa Receiver - RA-08H");

  // Initialize HardwareSerial for RA-08H communication
  LoRaSerial.begin(9600, SERIAL_8N1, D7, D6);
  delay(100); // Give some time for the module to start

  Serial.println("Configuring RA-08H...");

  // Send AT commands to configure the RA-08H
  // 1. Set LoRaWAN Join Mode to OTAA
  sendATCommand("AT+CJOINMODE=0");

  // 2. Set Device EUI
  char cmd[50];
  sprintf(cmd, "AT+CDEVEUI=%s", DEVEUI);
  sendATCommand(cmd);

  // 3. Set Application EUI
  sprintf(cmd, "AT+CAPPEUI=%s", APPEUI);
  sendATCommand(cmd);

  // 4. Set Application Key
  sprintf(cmd, "AT+CAPPKEY=%s", APPKEY);
  sendATCommand(cmd);

  // 5. Set Class Type (Class C is suitable for receivers needing immediate downlink)
  // However, for typical LoRaWAN, Class A or C is used. Class A only listens after TX.
  // For a dedicated receiver that needs to continuously listen, Class C is preferred.
  sendATCommand("AT+CCLASS=2"); // Class C for continuous listening

  // 6. Set Frequency Band Mask (IMPORTANT: Verify this mask for 865-867 MHz from RA-08H docs)
  // This must match the transmitter's frequency mask.
  sendATCommand("AT+CFREQBANDMASK=0001"); // Placeholder, check documentation for 865-867 MHz

  // 7. Save configuration
  sendATCommand("AT+CSAVE");
  delay(1000); // Give time for save

  Serial.println("RA-08H configuration complete. Attempting to join LoRaWAN network...");
  // 8. Join LoRaWAN network
  sendATCommand("AT+CJOIN=1,0,8,8");
}

void loop() {
  // Check join status
  String joinStatus = sendATCommand("AT+CJOIN?");
  if (joinStatus.indexOf("+CJOIN:OK") == -1) {
    Serial.println("\nModule not joined yet. Re-attempting join...");
    sendATCommand("AT+CJOIN=1,0,8,8"); // Try joining again
    delay(5000); // Wait before checking again
    return;
  } else {
    // Serial.println("Module is joined. Listening for messages...");
  }

  // Continuously read data from RA-08H
  if (LoRaSerial.available()) {
    String incomingData = LoRaSerial.readStringUntil('\n'); // Read until newline

    // Process incoming data
    if (incomingData.startsWith("+RDATA:")) {
      Serial.println("\n--- LoRa Data Received ---");
      Serial.print("Raw: ");
      Serial.println(incomingData);

      // Example parsing: +RDATA:<port>,<RSSI>,<SNR>,<payload_length>,<payload_data>
      // Find payload_data part
      int payloadStartIndex = incomingData.lastIndexOf(',') + 1;
      if (payloadStartIndex > 0) {
        String hexPayload = incomingData.substring(payloadStartIndex);
        hexPayload.trim(); // Remove any whitespace or newline
        Serial.print("Hex Payload: ");
        Serial.println(hexPayload);

        // Convert hex payload to ASCII
        String asciiPayload = hexToAscii(hexPayload);
        Serial.print("Decoded Message: ");
        Serial.println(asciiPayload);
      }
      Serial.println("--------------------------");
    } else {
      // Print other AT command responses or module status messages
      Serial.print("Module Info: ");
      Serial.println(incomingData);
    }
  }
}

// Function to send AT command and print response
String sendATCommand(const char* command) {
  // Optionally uncomment these lines for verbose debug output for every AT command sent
  // Serial.print("Sending: ");
  // Serial.println(command);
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
  // Optionally uncomment this line for verbose debug output for every AT command response
  // Serial.print("Response: ");
  // Serial.print(response);
  return response;
}

// Helper function to convert Hexadecimal String to ASCII String
String hexToAscii(const String &hex) {
  String ascii = "";
  for (int i = 0; i < hex.length(); i += 2) {
    String byteString = hex.substring(i, i + 2);
    char c = (char) strtol(byteString.c_str(), NULL, 16);
    ascii += c;
  }
  return ascii;
}