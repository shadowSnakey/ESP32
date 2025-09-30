// Define the button pins using an array
const int buttonPins[] = {D2, D1, D0}; // D2 (MID), D1 (UP), D0 (DOWN)
const int NUM_BUTTONS = 3;

// Debounce variables
const unsigned long DEBOUNCE_DELAY = 50; // milliseconds

// Arrays to store states for each button
int lastButtonStates[NUM_BUTTONS];
unsigned long lastDebounceTimes[NUM_BUTTONS];
int currentButtonStates[NUM_BUTTONS];

void setup() {
  Serial.begin(115200);

  // Set up all button pins in a loop
  for (int i = 0; i < NUM_BUTTONS; i++) {
    pinMode(buttonPins[i], INPUT);
    lastButtonStates[i] = LOW; // Initialize states
    currentButtonStates[i] = LOW;
    lastDebounceTimes[i] = 0;
  }
}

void loop() {
  for (int i = 0; i < NUM_BUTTONS; i++) {
    int reading = digitalRead(buttonPins[i]);

    // Check for state change
    if (reading != lastButtonStates[i]) {
      lastDebounceTimes[i] = millis();
    }

    // Debounce logic
    if ((millis() - lastDebounceTimes[i]) > DEBOUNCE_DELAY) {
      if (reading != currentButtonStates[i]) {
        currentButtonStates[i] = reading;
        if (currentButtonStates[i] == HIGH) {
          // Print which button was pressed
          if (i == 0) {
            Serial.println("MID button pressed!");
          } else if (i == 1) {
            Serial.println("UP button pressed!");
          } else if (i == 2) {
            Serial.println("DOWN button pressed!");
          }
        }
      }
    }
    lastButtonStates[i] = reading;
  }
}