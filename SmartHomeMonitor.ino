// Include necessary libraries
#include <Wire.h>
#include <Adafruit_RGBLCDShield.h>
#include <utility/Adafruit_MCP23017.h>
#include <TimerOne.h>

// Initialize the Adafruit RGB LCD Shield
Adafruit_RGBLCDShield lcd = Adafruit_RGBLCDShield();

// Define the states for the finite state machine
enum State {
  STATE_MAIN_DISPLAY,
  STATE_SHOW_OFF_DEVICES,
  STATE_SHOW_ON_DEVICES, 
  STATE_SHOW_STUDENT_ID
};

// Set the initial state
State currentState = STATE_MAIN_DISPLAY;

// Define custom characters for the LCD
byte arrow_down[8] = {
  0b00000,
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b10101,
  0b01010,
  0b00100
};

byte arrow_up[8] = {
  0b00100,
  0b01010,
  0b10101,
  0b00100,
  0b00100,
  0b00100,
  0b00100,
  0b00000
};

// Define constants for scrolling and display
const int SCROLL_SPEED = 500;
int scrollPosition = 0;
unsigned long previousMillis = 0;
const int DISPLAY_UPDATE_INTERVAL = 150;
unsigned long previousDisplayMillis = 0;


// Define student ID constant
const String myStudentID = "F228679";

// Define constants for device data structure
const int LENGTH = 26;
const int MAX_DEVICES = 10;
const int FUNCTION_LENGTH = 1;
const int DEVICEID_LENGTH = 3;
const int DEVICETYPE_LENGTH = 1;
const int DEVICELOC_LENGTH = 15;
const int DEVICEPOWER_LENGTH = 4;
const int DEVICELOC_LENGTH_MIN = 1;
const int DEVICESTATE_LENGTH = 3;

// Define constants for LCD colors and display text
const int LCD_COLOUR_ON = 2;
const int LCD_COLOUR_OFF = 3;
const String empty = "*";
const String ON = "ON";
const String OFF = "OFF";
const String PERCENT = "%";
const String TEMP = "`C";

// Define global variables for device display and input
int displayCounter = 0;
int NoOfDevicesAdded = 0;
int buttonPressed;
unsigned long timerInterval = 1000;
char inputString[LENGTH];
int stringIndex = 0;
bool readFlag = 0;

// Define global arrays for storing device information
char DeviceID[MAX_DEVICES][DEVICEID_LENGTH + 1];
char DeviceType[MAX_DEVICES][DEVICETYPE_LENGTH + 1];
char DeviceLocation[MAX_DEVICES][DEVICELOC_LENGTH + 1];
char DevicePower[MAX_DEVICES][DEVICEPOWER_LENGTH + 1];
char DeviceState[MAX_DEVICES][DEVICESTATE_LENGTH + 1];
char* myString[6];

// Initialize the system
void setup() {
  
  Serial.begin(9600);
  lcd.begin(16, 2);

  // Initialize device data arrays with empty values
  for (int i = 0; i < MAX_DEVICES; i++) {
    empty.toCharArray(DeviceID[i], 2);
    empty.toCharArray(DeviceType[i], 2);
    empty.toCharArray(DeviceLocation[i], 2);
    empty.toCharArray(DevicePower[i], 2);
    OFF.toCharArray(DeviceState[i], 4);
  }

  // Clear the input string buffer
  memset(inputString, 0, sizeof(inputString));
  //call startup function
  startup();

  // Create custom characters for the LCD display
  lcd.createChar(0, arrow_down);
  lcd.createChar(1, arrow_up);
}

// Main loop of the program
void loop() {
  // Read data from the serial monitor, if available
  if (Serial.available() > 0) {
    char incomingByte = Serial.read();
    if (incomingByte != '\n' && stringIndex < LENGTH - 1) {
      inputString[stringIndex] = incomingByte;
      stringIndex++;
      readFlag = 0;
    } else {
      inputString[stringIndex] = '\0';
      readFlag = 1;
    }
    NoOfDevicesAdded = CountDevices();
  }

  //calling update scroll position function
  updateScrollPosition();

  // Handle states based on the current state of the program
  switch (currentState) {
    case STATE_MAIN_DISPLAY:
      handleMainDisplayState();
      break;
    case STATE_SHOW_OFF_DEVICES:
      handleShowOffDevicesState();
      break;
    case STATE_SHOW_ON_DEVICES: 
      handleShowOnDevicesState();
      break;
    case STATE_SHOW_STUDENT_ID:
      handleShowStudentIDState();
      break;
  }
}

// Function to handle the main display state
void handleMainDisplayState() {
  // Process the input string if the read flag is set
  if (readFlag == 1) {
    readFlag = 0;
    Serial.println("Input string: " + String(inputString));
    switch (inputString[0]) {
      case 'A': // Add device
        if (addDevice() == 1) {
          Serial.println("Error Adding Device check the Protocol");
        }
        break;
      case 'S': // Change device state
        deviceState();
        break;
      case 'P': // Set device power
        setPower();
        break;
      case 'R': // Remove device
        Serial.println("Remove Function");
        removeDevice();
        break;
      case 'L': // List all devices to the serial monitor i did this functionality to help me debug my code
        Serial.println("List all Divices");
        showDevices();
        break;
      default: // Invalid input
        Serial.println("Wrong Format");
        break;
    }
    // Clear the input string buffer
    memset(inputString, 0, sizeof(inputString));
    stringIndex = 0;
  }
  // Limit the display counter to the number of added devices
  if (displayCounter > NoOfDevicesAdded) {
    displayCounter = NoOfDevicesAdded;
  }
  if (displayCounter < 0) {
    displayCounter = 0;
  }

  // Check for button presses with a debounce interval of 250 ms
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= 250) { // Debounce interval of 250 ms
    previousMillis = currentMillis;

    buttonPressed = lcd.readButtons();
    switch (buttonPressed) {
      case 8: // UP button
        displayCounter--;
        break;
      case 4: // DOWN button
        displayCounter++;
        break;
      case 1: // SELECT button
        currentState = STATE_SHOW_STUDENT_ID;
        break;
      case BUTTON_LEFT: // left button
        currentState = STATE_SHOW_OFF_DEVICES;
        break;
      case BUTTON_RIGHT: // right button
        currentState = STATE_SHOW_ON_DEVICES; 
        break;
    }
  }
  // Update the display based on the current state
  display();
}

// Function to handle the "show off devices" state
void handleShowOffDevicesState() {
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= 250) { // Debounce interval of 250 ms
    previousMillis = currentMillis;
    // Read button states from the LCD shield
    buttonPressed = lcd.readButtons();
    switch (buttonPressed) {
      case 8: // UP button
        displayCounter--;
        break;
      case 4: // DOWN button
        displayCounter++;
        break;
      case BUTTON_LEFT: // LEFT button
        currentState = STATE_MAIN_DISPLAY;
        break;
    }
  }
  // call displayOffDevices function to display devices that are currently off
  displayOffDevices();
}

// Function to handle the "show student ID" state
void handleShowStudentIDState() {
  unsigned long buttonPressStartTime = millis();
  bool buttonHeldForOneSecond = false;

  while (true) {
    // Read button states from the LCD shield
    buttonPressed = lcd.readButtons();

    if (buttonPressed & BUTTON_SELECT) {
      if (!buttonHeldForOneSecond && (millis() - buttonPressStartTime) >= 1000) {
        // Display the student ID and amount of free sram when the SELECT button is held for one second
        showStudentID();
        buttonHeldForOneSecond = true;
      }
    } else {
      if (buttonHeldForOneSecond) {
        // Clear the display and return to the main display state
        lcd.clear();
        currentState = STATE_MAIN_DISPLAY;
        break;
      }
    }

    if (Serial.available()) {
      // Process incoming serial commands if available
    }
  }
}

// Function to handle the "show on devices" state
void handleShowOnDevicesState() {
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= 250) { // Debounce interval of 250 ms
    previousMillis = currentMillis;
 
    // Read button states from the LCD shield 
    buttonPressed = lcd.readButtons();
    switch (buttonPressed) {
      case 8: // UP button
        displayCounter--;
        break;
      case 4: // DOWN button
        displayCounter++;
        break;
      case BUTTON_RIGHT: // RIGHT button
        currentState = STATE_MAIN_DISPLAY;
        break;
    }
  }

  displayOnDevices(); // Display devices that are currently on
}



// This function shows the student ID on the LCD display and calculates the amount of free SRAM left in the Arduino
void showStudentID (){
  // Set LCD backlight color to purple
    lcd.setBacklight(5);
    // Display the student ID on the first line of the LCD
    lcd.setCursor(0, 0); // Move cursor to the beginning of the first line
    lcd.print("StudentID:");
    lcd.setCursor(9, 0); // Move cursor to the end of the first line
    lcd.print(String(myStudentID));

   int freeSram = freeMemory(); // Call freeMemory() function and store the result in a variable
  // Display the free SRAM on the second line of the LCD
  lcd.setCursor(0, 1); // Move cursor to the beginning of the second line
  lcd.print("Free SRAM: ");
  lcd.print(freeSram);
    
}

// This function initializes the LCD display with 16 columns and 2 rows.
void InitDevices (){
  lcd.begin(16, 2);
}

// This addDevice function takes no input parameters and returns an integer value
int addDevice(){  // Return Fault code: 0 = no fault, 1 = Fault, 2 = No empty space available for a new device

  Serial.println("Adding Device");

  // Find the first available location to add the device
  int availableLocation = 99;
  for (int i=0 ; i < MAX_DEVICES ; i++){
    int result = strcmp(DeviceID[i], empty.c_str());

    if (result == 0) {
      //DEBUG: Serial.println("Loaction Available : " + String(i));
      availableLocation = i;
      break;
    } 
  }
  // If there is no available location, print a message to the serial monitor and return a fault code
  if (availableLocation == 99){Serial.println("No Empty space Avalilable" );return 2;}

  // Create an empty string and concatenate the inputString array into it
  int formatCounter = 0;
  String myString = ""; // create an empty string
  for (int i = 0; i < LENGTH; i++) {
    myString += inputString[i];
  }

  //Split the string into tokens separated by the '-' character and process them
  String token = "";
  while (myString.length() > 0) {
    int index = myString.indexOf('-');
    if (index == -1) {
      // if we don't find any more '-' characters, add the rest of the string as a token
      token = myString;
      myString = "";
    } else {
      // extract the substring before the '-' character and add it as a token
      token = myString.substring(0, index);
      myString = myString.substring(index + 1);
    }

    // Process each token based on the format counter
    if (formatCounter == 0){
      //do nothing
    } else if (formatCounter == 1){
      // Check if the device ID has the correct length and assign it to the DeviceID array
        if (token.length() != DEVICEID_LENGTH){Serial.println("! deviceID : " + token + " is not valid format"); return 1;}
      token.toCharArray(DeviceID[availableLocation], token.length() + 1);
    } else if (formatCounter == 2){
      // Check if the device type has the correct length and assign it to the DeviceType array
        if (token.length() != DEVICETYPE_LENGTH){Serial.println("! DeviceType : " + token + " is not valid format"); empty.toCharArray(DeviceID[availableLocation], 2); return 1;}
      token.toCharArray(DeviceType[availableLocation], token.length() + 1);
    } else if (formatCounter == 3){
      // Check if the device location has the correct length and assign it to the DeviceLocation array
        if (token.length() <= DEVICELOC_LENGTH_MIN){Serial.println("! DeviceLocation : " + token + " is not valid format"); empty.toCharArray(DeviceID[availableLocation], 2); empty.toCharArray(DeviceType[availableLocation], 2); return 1;}
      if (token.length() > 15){token.remove(15);}
      token.toCharArray(DeviceLocation[availableLocation], token.length() + 1);
      //Serial.println("tocken length" + String(token.length()));
    } 
      formatCounter++;
  }

  // Find the correct position to insert the new DeviceID and maintain alphabetical order
  int insertPosition = -1;
  for (int i = 0; i < availableLocation; i++) {
    if (strcmp(DeviceID[i], DeviceID[availableLocation]) > 0) {
      insertPosition = i;
      break;
    }
  }

  // If a position was found, shift elements down and insert the new device at the found position
  if (insertPosition != -1) {
    char tempID[DEVICEID_LENGTH + 1];
    char tempType[DEVICETYPE_LENGTH + 1];
    char tempLocation[15 + 1];

    strcpy(tempID, DeviceID[availableLocation]);
    strcpy(tempType, DeviceType[availableLocation]);
    strcpy(tempLocation, DeviceLocation[availableLocation]);

    for (int i = availableLocation; i > insertPosition; i--) {
      strcpy(DeviceID[i], DeviceID[i - 1]);
      strcpy(DeviceType[i], DeviceType[i - 1]);
      strcpy(DeviceLocation[i], DeviceLocation[i - 1]);
    }
    strcpy(DeviceID[insertPosition], tempID);
    strcpy(DeviceType[insertPosition], tempType);
    strcpy(DeviceLocation[insertPosition], tempLocation);
  }

  return 0;
}

// This function removes a device by taking the input string containing the DeviceID to be removed
int removeDevice() {
  // R-<DeviceID>
  // extract Device ID
  int formatCounter = 0;
  String myString = ""; // create an empty string
  for (int i = 0; i < LENGTH; i++) {
    myString += inputString[i];
  }

  String token = "";
  // Split the input string into tokens separated by the '-' character and process them
  while (myString.length() > 0) {
    int index = myString.indexOf('-');
    if (index == -1) {
      // if we don't find any more '-' characters, add the rest of the string as a token
      token = myString;
      myString = "";
    } else {
      // extract the substring before the '-' character and add it as a token
      token = myString.substring(0, index);
      myString = myString.substring(index + 1);
    }

    // Process each token based on the format counter
    if (formatCounter == 0) {
      //do nothing
    } else if (formatCounter == 1) {
       // Check if the device ID has the correct length
      if (token.length() != DEVICEID_LENGTH) {
        Serial.println("! deviceID : " + token + " is not valid format. Follow R-<3 Char Device ID>");
        return 1;
      }
      //find location of DeviceID in the array
      int availableLocation = 99;
      for (int i = 0; i < MAX_DEVICES; i++) {
        int result = strcmp(DeviceID[i], token.c_str());
        if (result == 0) {
          Serial.println("Device Found at: " + String(i));
          // Shift all devices after the removed device one position up in the array
          for (int j = i; j < MAX_DEVICES - 1; j++) {
            strcpy(DeviceID[j], DeviceID[j + 1]);
            strcpy(DeviceType[j], DeviceType[j + 1]);
            strcpy(DeviceLocation[j], DeviceLocation[j + 1]);
            strcpy(DevicePower[j], DevicePower[j + 1]);
            strcpy(DeviceState[j], DeviceState[j + 1]);
          }

          // Clear the last device in the arrays
          empty.toCharArray(DeviceID[MAX_DEVICES - 1], 2);
          empty.toCharArray(DeviceType[MAX_DEVICES - 1], 2);
          empty.toCharArray(DeviceLocation[MAX_DEVICES - 1], 2);
          empty.toCharArray(DevicePower[MAX_DEVICES - 1], 2);
          OFF.toCharArray(DeviceState[MAX_DEVICES - 1], 4);

          Serial.println("Device : " + token + " Removed ");
          break;
        }
      }
      // If the device is not found, print a message to the serial monitor
      if (availableLocation == 99) {
        Serial.println("No Device Found");
      }
    }
    formatCounter++;
  }
}

// This function counts the number of devices currently stored in the system
int CountDevices (){
  int emptyFlag = 0; // initialize empty flag variable to 0
  for (int i=0 ; i < MAX_DEVICES ; i++){  // loop through all devices
    int result = strcmp(DeviceID[i], empty.c_str());
    if (result != 0) { // if not empty
      emptyFlag ++;// increment empty flag variable
    }
  }
  return emptyFlag; // return number of non-empty devices
}

//DEBUG: This function is done for debugging for me to check if device were added modified, or removed correctly 
void showDevices(){
  int emptyFlag = 0;// initialize empty flag variable to 0
  for (int i=0 ; i < MAX_DEVICES ; i++){ // loop through all devices
    int result = strcmp(DeviceID[i], empty.c_str()); // compare device ID with empty string
    if (result != 0) { // if not empty
      emptyFlag ++; // increment empty flag variable
      // Print the device details, such as ID, type, location, power, and state
      Serial.println("DeviceID       [ " + String(i) + " ] = " + DeviceID[i]); 
      // print device ID
      Serial.println("deviceType     [ " + String(i) + " ] = " + DeviceType[i]);  // print device type
      Serial.println("deviceLocation [ " + String(i) + " ] = " + DeviceLocation[i]); // print device location
      Serial.println("devicePower    [ " + String(i) + " ] = " + DevicePower[i]); // print device power
      Serial.println("deviceState    [ " + String(i) + " ] = " + DeviceState[i]); // print device state
      Serial.println("---------------------------------------------------------------"); 
      // print separator
    }
  }
  if (emptyFlag <=0 ){Serial.println("No Devices Found");} // if no non-empty devices found, print message
}

// The following function sets the power level for a device
// The expected format of the input string is "P-DeviceID-PowerLevel"
// The function parses the input string and validates the device ID and power level
// It then updates the corresponding device's power level in the DevicePower array
int setPower(){  
   Serial.println("Power Function");
  //Find Device ID No to be changed
  //Initialize variables
  int formatCounter = 0;
  int availableLocation = 99;
      String myString = ""; // create an empty string
      // Loop through each character in the inputString array
      for (int i = 0; i < LENGTH; i++) {
      // Add the character to the myString variable
      myString += inputString[i];
      }
      // Create an empty string called token
      String token = "";
       // While myString is not empty
      while (myString.length() > 0) {
      // Find the index of the '-' character in myString
      int index = myString.indexOf('-');
      if (index == -1) {
        // if we don't find any more '-' characters, add the rest of the string as a token
        token = myString;
        myString = ""; //create an empty string
      } else {
        // extract the substring before the '-' character and add it as a token
        token = myString.substring(0, index);
        myString = myString.substring(index + 1);
      }

      // Check the value of formatCounter
      if (formatCounter == 0){
        //do nothing
      } else if (formatCounter == 1){
         // Check if the length of the token is equal to DEVICEID_LENGTH
         // If it's not, print an error message and return 1
        if (token.length() != DEVICEID_LENGTH){Serial.println("! deviceID : " + token + " is not valid format. Follow P-<3 Char Device ID>"); return 1;}

        // Loop through each device ID in the DeviceID array
        for (int i=0 ; i < MAX_DEVICES ; i++){
          // Compare the current device ID to the token using strcmp
          int result = strcmp(DeviceID[i], token.c_str());
          if (result == 0) {
            // If they match, set the availableLocation variable to the current index
            availableLocation = i;
            Serial.println("Device Found at: " + String(availableLocation));
          } 
        }
        // If no device was found, print an error message and return 1
        if (availableLocation == 99){Serial.println("No Device Found" ); return 1;}
        /**/
      } else if (formatCounter == 2){
            
            // S - 0 - 100 %
            // L - 0 - 100 %
            // T - 9 - 32 C%
            // O & C - Ignore

            // Create strings for the different device types
            String Speaker = "S";
            String Light  = "L";
            String Thermostat = "T";
            
            // Check the device type of the current device using strcmp
            if ((strcmp(DeviceType[availableLocation], Speaker.c_str())) == 0){
               // If it's a speaker, check if the token is a valid percentage value
              if ((token.toInt() >=0) && (token.toInt() <=100)){
                // If it is, add the PERCENT string to the token and store it in the DevicePower array
                token = token + PERCENT;
              token.toCharArray(DevicePower[availableLocation], token.length() + 1);
              }else{Serial.println("Speaker Value is not correct");return 1;} // If it's not, print an error message and return 1
            // Check the device type of the current device using strcmp
            }else if ((strcmp(DeviceType[availableLocation], Light.c_str())) == 0){
              // If it's a light, check if the token is a valid percentage value
              if ((token.toInt() >=0) && (token.toInt() <=100)){
                //If it is, add the PERCENT string to the token and store it in the DevicePower array
                token = token + PERCENT;
              token.toCharArray(DevicePower[availableLocation], token.length() + 1);
              }else{Serial.println("Light Value is not correct");return 1;} 
              //if it is not,print an error message and return 1

            }else if ((strcmp(DeviceType[availableLocation], Thermostat.c_str())) == 0){
              // If it's a Thermostat, check if the token is a valid percentage value
              if ((token.toInt() >=9) && (token.toInt() <=32)){
                //If it is, add the PERCENT string to the token and store it in the DevicePower array
                token = token + TEMP;
              token.toCharArray(DevicePower[availableLocation], token.length() + 1);
              }else{Serial.println("Speaker Value is not correct");return 1;}
              //if it is not,print an error message and return 1

            }else{

            }
            //any other cases than these are correct so device power can be modified
            Serial.println("Device : " + token + " Modified Power " );
            break;

      }
        formatCounter++;
    }
}

// This function changes the state of a device (ON/OFF)
int deviceState(){
  //P-DeviceID-<Power>
   Serial.println("State Function");
  //Find Device ID No to be changed
  int formatCounter = 0;
  int availableLocation = 99;
      String myString = ""; // create an empty string
      for (int i = 0; i < LENGTH; i++) {
      myString += inputString[i];
      }

      String token = "";
      while (myString.length() > 0) {
      int index = myString.indexOf('-');
      if (index == -1) {
        // if we don't find any more '-' characters, add the rest of the string as a token
        token = myString;
        myString = "";
      } else {
        // extract the substring before the '-' character and add it as a token
        token = myString.substring(0, index);
        myString = myString.substring(index + 1);
      }

       
      if (formatCounter == 0){
        //do nothing
      } else if (formatCounter == 1){
        if (token.length() != DEVICEID_LENGTH){Serial.println("! deviceID : " + token + " is not valid format. Follow P-<3 Char Device ID>"); return 1;}
        
        // Find the location of the device ID in the array
        for (int i=0 ; i < MAX_DEVICES ; i++){
          int result = strcmp(DeviceID[i], token.c_str());
          if (result == 0) {
            availableLocation = i;
            Serial.println("Device Found at: " + String(availableLocation));
          } 
        }
        if (availableLocation == 99){Serial.println("No Device Found" ); return 1;}
        
      } else if (formatCounter == 2){
            
             // Check if the token is "ON" or "OFF" and update the device state accordingly
           // int result = (strcmp("ON", token.c_str())) ;
            if ( ((strcmp("ON", token.c_str()))  == 0) || ((strcmp("OFF", token.c_str()))  == 0)) {
            Serial.println("SET to ON/OFF" );
            token.toCharArray(DeviceState[availableLocation],4);       
            }else{
            Serial.println("SET Invaid Protocol" );
            return 1;
            }

            
            //S-DeviceID - ON / OFF
            Serial.println("Device : " + token + " Modified State " );
            break;

      }
        formatCounter++;
    }
  // Find Device Type by Device ID No
  // check Unit of Power to be applied
  // Add Power and correponding Symbol 

}

// This function calculates the free memory available in the Arduino
int freeMemory() {
  extern int __heap_start, *__brkval; 
  int v; 
  return (int) &v - (__brkval == 0 ? (int) &__heap_start : (int) __brkval); 
}

// This function displays the device information on the LCD screen
void display() {
  static int prevDisplayCounter = -1;
  static int prevScrollPosition = -1;

  // Find the non-empty device slot
  int nonEmptyCounter = 0;
  for (int i = 0; i <= displayCounter; i++) {
    int result = strcmp(DeviceID[i], empty.c_str());
    if (result != 0) {
      nonEmptyCounter++;
    }
  }

  // Update previous display counter and scroll position
  if (prevDisplayCounter != nonEmptyCounter || prevScrollPosition != scrollPosition) {
    lcd.clear();
    prevDisplayCounter = nonEmptyCounter;
    prevScrollPosition = scrollPosition;
  }

  // Display the non-empty device slot
  int nonEmptySlot = -1;
  for (int i = 0; i < MAX_DEVICES; i++) {
    int result = strcmp(DeviceID[i], empty.c_str());
    if (result != 0) {
      nonEmptySlot++;
      if (nonEmptySlot == displayCounter) {
        // Display the device here
        // Remove up (^) arrow at the first device
        if (displayCounter == 0) {
          lcd.setCursor(0, 0);
          lcd.print(" ");
        } else {
          lcd.setCursor(0, 0);
          lcd.write(byte(1)); // arrow up
        }

        // Remove down (v) arrow at the last device
        if (displayCounter == NoOfDevicesAdded - 1 || NoOfDevicesAdded == 0) {
          lcd.setCursor(0, 1);
          lcd.print(" ");
        } else {
          lcd.setCursor(0, 1);
          lcd.write(byte(0)); // arrow down
        }

        int StateFlag = strcmp(DeviceState[i], ON.c_str());
        if (StateFlag == 0) {
          // Set the backlight color Yellow
          lcd.setBacklight(LCD_COLOUR_ON);
        } else {
          // Set the backlight color green
          lcd.setBacklight(LCD_COLOUR_OFF);
        }

        lcd.setCursor(1, 0); // First Line
        lcd.print(DeviceID[i]);

        lcd.setCursor(5, 0); // First Line
        for (int j = 0; j < 11; j++) {
          if (scrollPosition + j < strlen(DeviceLocation[i])) {
            lcd.print(DeviceLocation[i][scrollPosition + j]);
          } else {
            lcd.print(" ");
          }
        }

        lcd.setCursor(1, 1); // Second Line
        lcd.print(DeviceType[i]);

        lcd.setCursor(3, 1); // Second Line
        lcd.print(DeviceState[i]);

        lcd.setCursor(7, 1); // Second Line
        lcd.print(DevicePower[i]);

        break;
      }
    }
  }
}


//startup function prints q and makes background color of arduino in purple and when x is received prints BASIC on serial monitor also sets background color of arduino to white
void startup(){
  lcd.setBacklight(5); // Purple
  while(1){ //Startup check
    Serial.print("Q");
    if (Serial.available() > 0) {
      char incomingByte = Serial.read(); 
      if (incomingByte == 'X') { 
        break;
      } 
    }
    delay(1000);
  }
  Serial.println("\n\rBASIC");
  lcd.setBacklight(7); // White
}

String padString(String str) {
  if (str.length() < 15) {
    // pad the string with spaces
    int numSpaces = 15 - str.length();
    for (int i = 0; i < numSpaces; i++) {
      str += " ";
    }
  } else if (str.length() > 15) {
    // truncate the string
    str = str.substring(0, 15);
  }
  return str;
}

// This function displays the devices that are in the OFF state on the LCD screen
void displayOffDevices() {
  static int previousDisplayCounter = -1; //  variable to store the previous value of displayCounter
  int offDeviceIndex = 0;
  int displayIndex = 0;

  if (displayCounter < 0) {
    displayCounter = 0;
  }

  if (previousDisplayCounter != displayCounter) { //  condition to check if the displayCounter has changed
    lcd.clear();

    // Looping through the devices and displaying only those that are OFF
    for (int i = 0; i < NoOfDevicesAdded; i++) {
      if (strcmp(DeviceState[i], OFF.c_str()) == 0) {
        if (displayIndex == displayCounter) {
          lcd.setCursor(0, 0);

          if (displayCounter == 0) {
            lcd.print(" ");
          } else {
            lcd.write(byte(1)); // arrow up
          }

          // Display device information          
          lcd.print(DeviceID[i]);
          lcd.print(" ");
          lcd.print(DeviceLocation[i]);

          lcd.setCursor(0, 1);

          if (offDeviceIndex == NoOfDevicesAdded - 1 || NoOfDevicesAdded == 0) {
            lcd.print(" ");
          } else {
            lcd.write(byte(0)); // arrow down
          }

          // Display device information
          lcd.print(DeviceType[i]);
          lcd.print(" ");
          lcd.print(DeviceState[i]);
          lcd.print(" ");
          lcd.print(DevicePower[i]);
        }

        offDeviceIndex++;
        displayIndex++;

        if (displayIndex >= displayCounter + 1) {
          break;
        }
      }
    }

    // Set the backlight color yellow
    lcd.setBacklight(LCD_COLOUR_OFF);

    if (offDeviceIndex == 0) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("NOTHING's OFF");
    }

    previousDisplayCounter = displayCounter; // Update the previousDisplayCounter value
  }
}

// This function displays the devices that are in the ON state on the LCD screen
void displayOnDevices() {
  static int previousDisplayCounter = -1; //  variable to store the previous value of displayCounter
  int onDeviceIndex = 0;
  int displayIndex = 0;

  if (displayCounter < 0) {
    displayCounter = 0;
  }

  if (previousDisplayCounter != displayCounter) { // condition to check if the displayCounter has changed
    lcd.clear();
    // Loop through the devices and display only those that are ON
    for (int i = 0; i < NoOfDevicesAdded; i++) {
      if (strcmp(DeviceState[i], ON.c_str()) == 0) {
        if (displayIndex == displayCounter) {
          lcd.setCursor(0, 0);

          if (displayCounter == 0) {
            lcd.print(" ");
          } else {
            lcd.write(byte(1)); // arrow up
          }
          // Display device information
          lcd.print(DeviceID[i]);
          lcd.print(" ");
          lcd.print(DeviceLocation[i]);

          lcd.setCursor(0, 1);

          if (onDeviceIndex == NoOfDevicesAdded - 1 || NoOfDevicesAdded == 0) {
            lcd.print(" ");
          } else {
            lcd.write(byte(0)); // arrow down
          }
          // Display device information
          lcd.print(DeviceType[i]);
          lcd.print(" ");
          lcd.print(DeviceState[i]);
          lcd.print(" ");
          lcd.print(DevicePower[i]);
        }

        onDeviceIndex++;
        displayIndex++;

        if (displayIndex >= displayCounter + 1) {
          break;
        }
      }
    }

    // Set the backlight color green
    lcd.setBacklight(LCD_COLOUR_ON);

    if (onDeviceIndex == 0) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("NOTHING's ON");
    }

    previousDisplayCounter = displayCounter; // Update the previousDisplayCounter value
  }
}

// This function updates the scroll position of the device location text on the LCD screen
void updateScrollPosition() {
  static unsigned long lastScrollTime = 0;
  // Check if it's time to update the scroll position
  if (millis() - lastScrollTime >= SCROLL_SPEED) {
    lastScrollTime = millis();// Update the last scroll time
    // Scroll only if the device location text is longer than 11 characters
    if (strlen(DeviceLocation[displayCounter]) > 11) {
      scrollPosition++;// Increment the scroll position
      // Reset the scroll position if it reaches the end of the device location text
      if (scrollPosition >= strlen(DeviceLocation[displayCounter]) - 10) {
        scrollPosition = 0;
      }
    } else {
      scrollPosition = 0; // No scrolling required if the device location text is shorter than 11 characters
    }
  }
}