//Title: N.O.I.S.E. : Noise Observation and Intelligent Sound Evaluation

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
)
LiquidCrystal_I2C lcd(0x27, 20, 4);  

// Pin definitions
const int buzzerPin = 8;
const int selectUpPin = 4;
const int selectDownPin = 5;
const int increasePin = 6;
const int decreasePin = 7;
const int ledGreenPin = 2;
const int ledRedPin = 3;
const int soundSensorAPin = A0;
const int soundSensorBPin = A1;
const int soundSensorCPin = A2;

// Menu configuration
const char* menuOptions[] = {"School", "College", "Office", "Library"};
const int menuSize = 4;
int currentMenuIndex = 0;

// Default dB limits for each location
const int defaultDbLimits[4] = {55, 40, 50, 25};
int currentDbLimit = 55;
int selectedLocationIndex = -1;

int soundLevel1 = 0;
int soundLevel2 = 0;
int soundLevel3 = 0;

const int numReadings = 5;
int readings1[numReadings];
int readings2[numReadings];
int readings3[numReadings];
int readIndex = 0;
int total1 = 0, total2 = 0, total3 = 0;
int average1 = 0, average2 = 0, average3 = 0;

// Program states
enum SystemState {
  STATE_SELECTING,      // Choosing location
  STATE_SETTING_LIMIT,  // Setting dB limit
  STATE_MONITORING      // Monitoring sound levels
};
SystemState currentState = STATE_SELECTING;

// Button states for debouncing
bool lastSelectUpState = LOW;
bool lastSelectDownState = LOW;
bool lastIncreaseState = LOW;
bool lastDecreaseState = LOW;

unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 200;

// Sound monitoring timing
unsigned long lastSoundReadTime = 0;
const unsigned long soundReadInterval = 1000; //Change the soundInterval

// Hold button timing
unsigned long increasePressStartTime = 0;
bool isIncreaseHeld = false;
const unsigned long holdRequiredTime = 2000; // 2 seconds hold

void setup() {
  // Initialize pins
  pinMode(selectUpPin, INPUT_PULLUP);
  pinMode(selectDownPin, INPUT_PULLUP);
  pinMode(increasePin, INPUT_PULLUP);
  pinMode(decreasePin, INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);
  pinMode(ledGreenPin, OUTPUT);
  pinMode(ledRedPin, OUTPUT);
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  
  // Set initial LED state
  digitalWrite(ledGreenPin, HIGH);
  digitalWrite(ledRedPin, LOW);
  
  // Initialize readings for averaging
  for (int i = 0; i < numReadings; i++) {
    readings1[i] = 0;
    readings2[i] = 0;
    readings3[i] = 0;
  }

  lcdWelcome();
  delay(4000);
  lcdTitle();
  delay(4000);
  lcdMembersA();
  delay(4000);
  lcdMembersB();
  delay(4000);
  lcdClear();
  
  // Display menu
  updateDisplay();
}

void loop() {
  readButtons();
  
  if (currentState == STATE_MONITORING) {
    readSoundSensors();
    checkSoundLevel();
  }
}

void readButtons() {
  // Read current button states (INPUT_PULLUP so LOW = pressed)
  bool currentUpState = !digitalRead(selectUpPin);
  bool currentDownState = !digitalRead(selectDownPin);
  bool currentIncreaseState = !digitalRead(increasePin);
  bool currentDecreaseState = !digitalRead(decreasePin);
  
  // Debounce check for UP/DOWN buttons only
  if ((millis() - lastDebounceTime) > debounceDelay) {
    bool displayChanged = false;
    
    if (currentState == STATE_SELECTING) {
      //Selection UP/Down
      if (currentUpState && !lastSelectUpState) {
        if (currentMenuIndex > 0) {
          currentMenuIndex--;
          displayChanged = true;
        }
        lastDebounceTime = millis();
      }
      
      if (currentDownState && !lastSelectDownState) {
        if (currentMenuIndex < menuSize - 1) {
          currentMenuIndex++;
          displayChanged = true;
        }
        lastDebounceTime = millis();
      }
      
      // SELECTION MODE - Increase button to select location
      if (currentIncreaseState && !lastIncreaseState) {
        selectLocation();
        displayChanged = true;
        lastDebounceTime = millis();
      }
    }
    
    else if (currentState == STATE_SETTING_LIMIT) {
      // SETTING MODE - Increase/Decrease buttons to adjust dB limit (short press)
      if (currentIncreaseState && !lastIncreaseState) {
        if (currentDbLimit < 120) {
          currentDbLimit++;
          displayChanged = true;
        }
        lastDebounceTime = millis();
      }
      
      if (currentDecreaseState && !lastDecreaseState) {
        if (currentDbLimit > 0) {
          currentDbLimit--;
          displayChanged = true;
        }
        lastDebounceTime = millis();
      }
      
      // SETTING MODE - Select Down button to go back to selection
      if (currentDownState && !lastSelectDownState) {
        currentState = STATE_SELECTING;
        selectedLocationIndex = -1;
        isIncreaseHeld = false;
        displayChanged = true;
        lastDebounceTime = millis();
      }
    }
    
    else if (currentState == STATE_MONITORING) {
      // MONITORING MODE - Select Down button to go back to selection
      if (currentDownState && !lastSelectDownState) {
        currentState = STATE_SELECTING;
        selectedLocationIndex = -1;
        displayChanged = true;
        lastDebounceTime = millis();
      }
    }
    
    // Update LCD only if something changed
    if (displayChanged) {
      updateDisplay();
    }
  }
  
  // Handle HOLD button for confirming dB limit in SETTING_LIMIT mode
  if (currentState == STATE_SETTING_LIMIT) {
    if (currentIncreaseState && !lastIncreaseState) {
      // Button just pressed - start timing
      increasePressStartTime = millis();
      isIncreaseHeld = false;
    }
    
    if (currentIncreaseState && !isIncreaseHeld) {
      // Button is being held - check if hold time is reached
      if (millis() - increasePressStartTime >= holdRequiredTime) {
        isIncreaseHeld = true;
        confirmAndStartMonitoring();
        updateDisplay();
      }
    }
    
    if (!currentIncreaseState && isIncreaseHeld) {
      // Button released after hold
      isIncreaseHeld = false;
    }
  }
  
  // Update last states
  lastSelectUpState = currentUpState;
  lastSelectDownState = currentDownState;
  lastIncreaseState = currentIncreaseState;
  lastDecreaseState = currentDecreaseState;
}

void selectLocation() {
  selectedLocationIndex = currentMenuIndex;
  currentDbLimit = defaultDbLimits[selectedLocationIndex];
  currentState = STATE_SETTING_LIMIT;
}

void confirmAndStartMonitoring() {
  currentState = STATE_MONITORING;
}

void readSoundSensors() {
  if (millis() - lastSoundReadTime >= soundReadInterval) {
    lastSoundReadTime = millis();
    
    // Read analog values from sound sensors
    int rawValue1 = analogRead(soundSensorAPin);
    int rawValue2 = analogRead(soundSensorBPin);
    int rawValue3 = analogRead(soundSensorCPin);
    
    // Convert analog reading (0-1023) to dB (0-120)
    int newValue1 = map(rawValue1, 0, 1023, 0, 120);
    int newValue2 = map(rawValue2, 0, 1023, 0, 120);
    int newValue3 = map(rawValue3, 0, 1023, 0, 120);
    
    // Apply averaging for smoother readings (optional)
    total1 = total1 - readings1[readIndex];
    total2 = total2 - readings2[readIndex];
    total3 = total3 - readings3[readIndex];
    
    readings1[readIndex] = newValue1;
    readings2[readIndex] = newValue2;
    readings3[readIndex] = newValue3;
    
    total1 = total1 + readings1[readIndex];
    total2 = total2 + readings2[readIndex];
    total3 = total3 + readings3[readIndex];
    
    readIndex = (readIndex + 1) % numReadings;
    
    soundLevel1 = total1 / numReadings;
    soundLevel2 = total2 / numReadings;
    soundLevel3 = total3 / numReadings;
    
    updateDisplay();
  }
}

void checkSoundLevel() {
  // Check if any sound sensor exceeds the limit
  if (soundLevel1 > currentDbLimit || soundLevel2 > currentDbLimit || soundLevel3 > currentDbLimit) {
    // Sound exceeds limit - activate alert
    digitalWrite(ledGreenPin, LOW);
    digitalWrite(ledRedPin, HIGH);
    digitalWrite(buzzerPin, HIGH);
  } else {
    // Sound is normal
    digitalWrite(ledGreenPin, HIGH);
    digitalWrite(ledRedPin, LOW);
    digitalWrite(buzzerPin, LOW);
  }
}

void updateDisplay() {
  lcd.clear();
  
  if (currentState == STATE_SELECTING) {
    // Display selection menu
    for (int i = 0; i < menuSize; i++) {
      lcd.setCursor(4, i);
      lcd.print(i + 1);
      lcd.print(". ");
      lcd.print(menuOptions[i]);
    }

    lcd.setCursor(0, currentMenuIndex);
    lcd.print("->>");
  }
  
  else if (currentState == STATE_SETTING_LIMIT) {
    lcd.setCursor(0, 0);
    lcd.print("set db limit ");
    lcd.setCursor(8, 1);
    lcd.print(currentDbLimit);
  }
  
  else if (currentState == STATE_MONITORING) {
    lcd.setCursor(0, 0);
    lcd.print("Sound Level1= ");
    lcd.print(soundLevel1);
    lcd.print(" dB");
    
    lcd.setCursor(0, 1);
    lcd.print("Sound Level2= ");
    lcd.print(soundLevel2);
    lcd.print(" dB");
    
    lcd.setCursor(0, 2);
    lcd.print("Sound Level3= ");
    lcd.print(soundLevel3);
    lcd.print(" dB");
  }
}

//LCD Intros

//LCD Intro

void lcdClear(){
  lcd.clear();
}

void lcdWelcome(){
  lcdClear();
  lcd.setCursor(0,0);
  lcd.print("--------------------");
  lcd.setCursor(0,1);
  lcd.print("       WELCOME      ");
  lcd.setCursor(0,2);
  lcd.print("                    ");
  lcd.setCursor(0,3);
  lcd.print("--------------------");
}


void lcdTitle(){
  lcdClear();
  lcd.setCursor(0,0);
  lcd.print(" N.O.I.S.E.: Noise  ");
  lcd.setCursor(0,1);
  lcd.print("  Observation and   ");
  lcd.setCursor(0,2);
  lcd.print("     Intelligent    ");
  lcd.setCursor(0,3);
  lcd.print("  Sound Evaluation  ");
}

void lcdMembersA(){
  lcdClear();
  lcd.setCursor(0,0);
  lcd.print("      Members:      ");
  lcd.setCursor(0,1);
  lcd.print("Carl Dominict, Ahron");
  lcd.setCursor(0,2);
  lcd.print("Allison, Arabella,  ");
  lcd.setCursor(0,3);
  lcd.print("Charlz Benedict, Jed");
}

void lcdMembersB(){
  lcdClear();
  lcd.setCursor(0,0);
  lcd.print("--------------------");
  lcd.setCursor(0,1);
  lcd.print("     Cyrus John     ");
  lcd.setCursor(0,2);
  lcd.print(" Trisha, Cristopher ");
  lcd.setCursor(0,3);
  lcd.print("--------------------");
}