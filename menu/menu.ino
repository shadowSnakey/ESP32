#include <TFT_eSPI.h>
#include <SPI.h>
TFT_eSPI tft = TFT_eSPI();

const int BACKGROUND_COLOR = TFT_ORANGE; 

// Button constants and state variables from user's snippet
const int buttonPins[] = {D1, D0, D2}; // D1: UP, D0: DOWN, D2: MID
const int NUM_BUTTONS = 3;
const unsigned long DEBOUNCE_DELAY = 50;
int lastButtonStates[NUM_BUTTONS];
unsigned long lastDebounceTimes[NUM_BUTTONS];
int currentButtonStates[NUM_BUTTONS];
// New state array to track the previous debounced state
int previousButtonStates[NUM_BUTTONS];

// Menu content definitions
const char* mainMenuItems[] = {"LOCATION", "CARD", "MESSAGE", "BLUETOOTH", "WIFI", "SAVE", "SETTINGS"};
const int numMainMenuItems = 7;

const char* locationSubMenuItems[] = {"<-", "DETAILS", "TRACK"};
const int numLocationSubMenuItems = 3;

const char* cardSubMenuItems[] = {"<-", "READ", "WRITE", "EMULATE"};
const int numCardSubMenuItems = 4;

const char* messageSubMenuItems[] = {"<-", "SEND", "INBOX"};
const int numMessageSubMenuItems = 3;

// State machine for screen management
enum ScreenState {
  MAIN_MENU,
  LOCATION_MENU,
  CARD_MENU,
  MESSAGE_MENU,
  BLUETOOTH_MENU,
  WIFI_MENU,
  SAVE_MENU,
  SETTINGS_MENU,
  LOCATION_DETAILS_PAGE,
  LOCATION_TRACK_PAGE,
  CARD_READ_PAGE,
  CARD_WRITE_PAGE,
  CARD_EMULATE_PAGE,
  MESSAGE_SEND_PAGE,
  MESSAGE_INBOX_PAGE
};

ScreenState currentScreenState = MAIN_MENU;
int currentMenuSelection = 0;

/**
 * @brief Draws a menu on the screen with a title, options, and a highlighted selection.
 * @param title The title of the menu page.
 * @param options An array of string literals for the menu options.
 * @param numOptions The number of options in the array.
 * @param selectedIndex The index of the currently selected option.
 */
void drawMenu(const char* title, const char* options[], int numOptions, int selectedIndex) {
  tft.fillScreen(BACKGROUND_COLOR);
  tft.setCursor(0, 0);
  tft.setTextColor(TFT_WHITE);
  tft.setTextFont(4);
  tft.setTextDatum(TC_DATUM);
  tft.drawString(title, tft.width() / 2, 20);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);

  for (int i = 0; i < numOptions; i++) {
    tft.setTextColor(TFT_WHITE, BACKGROUND_COLOR);
    if (i == selectedIndex) {
      tft.setTextColor(TFT_BLACK, TFT_ORANGE);
    }
    tft.drawString(options[i], 20, 70 + i * 30);
  }
}

/**
 * @brief Handles button debouncing and updates the current button states.
 */
void debounceButtons() {
  for (int i = 0; i < NUM_BUTTONS; i++) {
    int reading = digitalRead(buttonPins[i]);
    if (reading != lastButtonStates[i]) {
      lastDebounceTimes[i] = millis();
    }
    if ((millis() - lastDebounceTimes[i]) > DEBOUNCE_DELAY) {
      if (reading != currentButtonStates[i]) {
        currentButtonStates[i] = reading;
      }
    }
    lastButtonStates[i] = reading;
  }
}

/**
 * @brief Displays the main menu and sets the initial state.
 */
void showMainMenu() {
  currentMenuSelection = 0;
  currentScreenState = MAIN_MENU;
  drawMenu("Main Menu", mainMenuItems, numMainMenuItems, currentMenuSelection);
}

/**
 * @brief Displays the sub-menu for the selected main menu item.
 */
void showSubMenu(int subMenuIndex) {
  currentMenuSelection = 0;
  switch (subMenuIndex) {
    case 0: // Main menu item "1"
      currentScreenState = LOCATION_MENU;
      drawMenu("LOCATION", locationSubMenuItems, numLocationSubMenuItems, currentMenuSelection);
      break;
    case 1: // Main menu item "2"
      currentScreenState = CARD_MENU;
      drawMenu("CARD", cardSubMenuItems,  numCardSubMenuItems, currentMenuSelection);
      break;
    case 2: // Main menu item "3"
      currentScreenState = MESSAGE_MENU;
      drawMenu("MESSAGE", messageSubMenuItems, numMessageSubMenuItems, currentMenuSelection);
      break;
    case 3: // Main menu item "4"
      //currentScreenState = BLUETOOTH_MENU;
      //drawMenu("BLUETOOTH", subMenuItems, numSubMenuItems, currentMenuSelection);
      break;
    case 4: // Main menu item "5"
      //currentScreenState = WIFI_MENU;
      //drawMenu("WIFI", subMenuItems, numSubMenuItems, currentMenuSelection);
      break;
    case 5: // Main menu item "6"
      //currentScreenState = SAVE_MENU;
      //drawMenu("SAVE", subMenuItems, numSubMenuItems, currentMenuSelection);
      break;
    case 6: // Main menu item "7"
      //currentScreenState = SETTINGS_MENU;
      //drawMenu("SETTINGS", subMenuItems, numSubMenuItems, currentMenuSelection);
      break;
  }
}

/**
 * @brief Sets up the hardware and initial display state.
 */
void setup() {
  Serial.begin(115200);
  GnssSetup();
  cardSetup();
  // TFT initialization and settings
  tft.init();
  pinMode(D5, OUTPUT);
  analogWrite(D5, 50); 
  delay(100);
  tft.setRotation(0); // 0 is portrait, 1 is landscape
  tft.fillScreen(BACKGROUND_COLOR);

  // Configure button pins as inputs (active-high buttons)
  for (int i = 0; i < NUM_BUTTONS; i++) {
    pinMode(buttonPins[i], INPUT);
    // Initialize states to LOW, since that's the default state for active-high buttons
    lastButtonStates[i] = LOW;
    currentButtonStates[i] = LOW;
    previousButtonStates[i] = LOW; 
    lastDebounceTimes[i] = 0;
  }

  // Display the initial menu screen
  showMainMenu();
}

/**
 * @brief The main loop that handles screen logic and button presses.
 */
void loop() {
  // Read and debounce the buttons
  debounceButtons();
  
  // Check for button presses (rising edge detection)
  bool upPressed = (currentButtonStates[0] == HIGH && previousButtonStates[0] == LOW);
  bool downPressed = (currentButtonStates[1] == HIGH && previousButtonStates[1] == LOW);
  bool midPressed = (currentButtonStates[2] == HIGH && previousButtonStates[2] == LOW);

  // State machine logic
  switch (currentScreenState) {
    case MAIN_MENU:
      if (upPressed) {
        currentMenuSelection--;
        if (currentMenuSelection < 0) {
          currentMenuSelection = numMainMenuItems - 1;
        }
        drawMenu("Main Menu", mainMenuItems, numMainMenuItems, currentMenuSelection);
      }
      if (downPressed) {
        currentMenuSelection++;
        if (currentMenuSelection >= numMainMenuItems) {
          currentMenuSelection = 0;
        }
        drawMenu("Main Menu", mainMenuItems, numMainMenuItems, currentMenuSelection);
      }
      if (midPressed) {
        showSubMenu(currentMenuSelection);
      }
      break;

    case LOCATION_MENU:
      locationMenu(upPressed, downPressed, midPressed);
      break;
    case CARD_MENU: 
      cardMenu(upPressed, downPressed, midPressed);
      break;
    case MESSAGE_MENU:
      messageMenu(upPressed, downPressed, midPressed);
      break;
    case BLUETOOTH_MENU:
      break;
    case WIFI_MENU:
      break;
    case SAVE_MENU:
      break;
    case SETTINGS_MENU:
      break;
    case LOCATION_DETAILS_PAGE:
      locationDetailsPage(upPressed, downPressed, midPressed);
      break;
    case LOCATION_TRACK_PAGE:
      locationTrackPage(upPressed, downPressed, midPressed);
      break;
    case CARD_READ_PAGE:
      CardReadPage(upPressed, downPressed, midPressed);
      break;
    case CARD_WRITE_PAGE:
      CardWritePage(upPressed, downPressed, midPressed);
      break;
    case CARD_EMULATE_PAGE:
      CardEmulatePage(upPressed, downPressed, midPressed);
      break;
    case MESSAGE_SEND_PAGE:
      MessageSendPage(upPressed, downPressed, midPressed);
      break;
    case MESSAGE_INBOX_PAGE:
      MessageInboxPage(upPressed, downPressed, midPressed);
      break;
  }

  // Update previous button states for the next loop cycle
  for (int i = 0; i < NUM_BUTTONS; i++) {
    previousButtonStates[i] = currentButtonStates[i];
  }

  // A small delay to prevent rapid-fire button events and reduce CPU usage
  delay(10); 
}
