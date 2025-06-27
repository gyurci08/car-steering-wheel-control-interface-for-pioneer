#include <SPI.h>

// Pin Definitions
const int CS = 10;
const int steeringWheelPin = A4;

// Button Codes
enum Button {
  BUTTON_NONE = 0,
  VOL_UP,
  VOL_DN,
  PREV_TR,
  NEXT_TR,
  MODE,
  MUTE
};

// MCP41100 Address
const byte address = 0x11;

// Button Value Ranges (updated to your values)
const int BUTTON_RANGES[][2] = {
  {1000, 1010},   // VOL_UP
  {1016, 1020},   // VOL_DN
  {967, 970},     // PREV_TR
  {991, 994},     // NEXT_TR
  {924, 927},     // MODE
  {847, 849}      // MUTE
};

// Resistance values for each button
const int BUTTON_RESISTANCES[] = {
  0,      // NONE
  42,     // VOL_UP
  62,     // VOL_DN
  28,     // PREV_TR
  21,     // NEXT_TR
  4,      // MODE
  8       // MUTE
};

// Debounce variables
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;
Button lastStableButton = BUTTON_NONE;
Button currentButton = BUTTON_NONE;

// Volume averaging variables
const int VOL_AVG_SAMPLES = 5;
unsigned long lastVolumePress = 0;
const unsigned long VOL_REPEAT_DELAY = 200;  // Repeat rate for held buttons

void setup() {
  pinMode(CS, OUTPUT);
  pinMode(steeringWheelPin, INPUT);
  Serial.begin(9600);
  SPI.begin();
  delay(100);
}

void loop() {
  Button detectedButton = getButton();
  
  // Debounce logic
  if (detectedButton != currentButton) {
    lastDebounceTime = millis();
    currentButton = detectedButton;
  }
  
  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (currentButton != lastStableButton) {
      lastStableButton = currentButton;
      handleButton(lastStableButton);
      
      // Reset volume repeat timer on new press
      if (lastStableButton == VOL_UP || lastStableButton == VOL_DN) {
        lastVolumePress = millis();
      }
    }
    
    // Handle volume button repeats
    if ((lastStableButton == VOL_UP || lastStableButton == VOL_DN) && 
        (millis() - lastVolumePress) > VOL_REPEAT_DELAY) {
      handleButton(lastStableButton);
      lastVolumePress = millis();
    }
  }
  delay(10);
}

Button getButton() {
  int r = analogRead(steeringWheelPin);
   // Serial.println(r);  // Uncomment for debugging

  // Handle VOL_UP with averaging
  if (r >= BUTTON_RANGES[0][0] && r <= BUTTON_RANGES[0][1]) {
    int avg = getAveragedReading(VOL_AVG_SAMPLES);
    if (avg >= BUTTON_RANGES[0][0] && avg <= BUTTON_RANGES[0][1]) {
      return VOL_UP;
    }
  }
  
  // Handle VOL_DN with averaging
  if (r >= BUTTON_RANGES[1][0] && r <= BUTTON_RANGES[1][1]) {
    int avg = getAveragedReading(VOL_AVG_SAMPLES);
    if (avg >= BUTTON_RANGES[1][0] && avg <= BUTTON_RANGES[1][1]) {
      return VOL_DN;
    }
  }
  
  // Other buttons (single reading)
  for (int i = 2; i < 6; i++) {
    if (r >= BUTTON_RANGES[i][0] && r <= BUTTON_RANGES[i][1]) {
      return (Button)(i + 1);
    }
  }
  
  return BUTTON_NONE;
}

int getAveragedReading(int samples) {
  int total = 0;
  for (int i = 0; i < samples; i++) {
    total += analogRead(steeringWheelPin);
    delay(2);  // Short delay between samples
  }
  return total / samples;
}

void handleButton(Button btn) {
  if (btn == BUTTON_NONE) {
    digitalPotWrite(0);
    return;
  }
  
  digitalPotWrite(BUTTON_RESISTANCES[btn]);
  
  switch (btn) {
    case VOL_UP:   Serial.println("Volume Up"); break;
    case VOL_DN:   Serial.println("Volume Down"); break;
    case PREV_TR:  Serial.println("Previous Track"); break;
    case NEXT_TR:  Serial.println("Next Track"); break;
    case MODE:     Serial.println("Mode"); break;
    case MUTE:     Serial.println("Mute"); break;
    default:       break;
  }
}

void digitalPotWrite(int value) {
  digitalWrite(CS, LOW);
  SPI.transfer(address);
  SPI.transfer(value);
  digitalWrite(CS, HIGH);
}
