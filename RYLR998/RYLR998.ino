#include <HardwareSerial.h> // For using hardware serial ports

// Define the serial port for communication with the RYLR998
// Assuming you're using a hardware serial port on the Xiao ESP32C6
// Adjust these pins based on your wiring if you're not using D6/D7 (Serial1 on some ESP32 boards)
// For Xiao ESP32C6, typical hardware serial pins are:
// TX: GPIO_17, RX: GPIO_18 (Serial1)
// Please confirm the actual pins for Serial1 on your specific Xiao ESP32C6 board
// For this example, let's assume we'll use a SoftwareSerial-like approach on other pins,
// or configure HardwareSerial if your board defines Serial1 on accessible pins.
// If your Xiao ESP32C6 has a dedicated Serial1 or Serial2, use that.
// Let's use a software-like approach for demonstration if you don't want to use the default Serial1 pins.
// However, the ESP32C6 has multiple hardware UARTS. Let's try to use one.

// Using Serial1 for RYLR998 communication (check your Xiao ESP32C6 pinout for Serial1 TX/RX)
// On many ESP32 boards, Serial1 might be on GPIO 17 (TX) and GPIO 18 (RX).
// For the Seeed Studio XIAO ESP32C6, let's assume we use a free hardware serial port.
// For simplicity, let's use the default Serial1 if available, otherwise specify pins.
// Given the common use case, we'll configure a new HardwareSerial instance on chosen pins.
HardwareSerial LoRaSerial(1); // Use UART1 (index 1)

const int LORA_RX_PIN = D7; // Example: Xiao D7 (GPIO 7) connected to RYLR998 TXD
const int LORA_TX_PIN = D6; // Example: Xiao D6 (GPIO 6) connected to RYLR998 RXD

void setup() {
  // Initialize USB Serial for debugging (at 115200 baud)
  Serial.begin(115200);
  while (!Serial); // Wait for Serial Monitor to open

  Serial.println("RYLR998 AT Command Tester");
  Serial.println("-------------------------");
  Serial.println("Type AT commands in the Serial Monitor and press Enter.");
  Serial.println("Responses will be displayed below.");

  // Initialize LoRa Serial (RYLR998 communication) at 115200 baud
  // The RYLR998 default baud rate is 115200.
  LoRaSerial.begin(115200, SERIAL_8N1, LORA_RX_PIN, LORA_TX_PIN);

  // Small delay to allow modules to initialize
  delay(100);
}

void loop() {
  // Read from USB Serial Monitor (your input) and send to RYLR998
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n'); // Read until newline
    command.trim(); // Remove leading/trailing whitespace

    if (command.length() > 0) {
      Serial.print("Sending: ");
      Serial.println(command);

      // Send the command to the RYLR998, append carriage return and newline
      LoRaSerial.print(command + "\r\n"); // RYLR998 expects CR+LF

      // Give some time for the RYLR998 to respond
      delay(200); // Adjust this delay based on expected response time
    }
  }

  // Read from RYLR998 and send to USB Serial Monitor (display response)
  if (LoRaSerial.available()) {
    Serial.print("Received: ");
    while (LoRaSerial.available()) {
      Serial.write(LoRaSerial.read());
    }
    Serial.println(); // Newline after receiving response
  }
}