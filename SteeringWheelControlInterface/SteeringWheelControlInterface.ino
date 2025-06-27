#include <SPI.h>

// MCP41100 SPI address
const byte MCP41100_ADDRESS = 0x11;
const int CS_PIN = 10;
const int STEERING_WHEEL_PIN = A4;

// Gombkódok (enum)
enum Button {
  NONE = 0,
  VOL_UP,
  VOL_DN,
  PREV_TR,
  NEXT_TR,
  MODE,
  MUTE
};

// Gombhoz tartozó MCP41100 értékek és szövegek
struct ButtonAction {
  int potValue;
  const char* label;
};

const ButtonAction buttonActions[] = {
  {0,         "None"},          // NONE
  {42,        "Volume Up"},     // VOL_UP
  {62,        "Volume Down"},   // VOL_DN
  {28,        "Previous Track"},// PREV_TR
  {21,        "Next Track"},    // NEXT_TR
  {4,         "Mode"},          // MODE
  {8,         "Mute"}           // MUTE
};

// Gomb analóg tartományai (min, max)
struct ButtonRange {
  int minVal;
  int maxVal;
};

const ButtonRange buttonRanges[] = {
  {0, 0},         // NONE, nem használjuk
  {1007, 1008},     // VOL_UP
  {1016, 1018},     // VOL_DN
  {967, 968},     // PREV_TR
  {992, 993},     // NEXT_TR
  {924, 925},     // MODE
  {847, 848}      // MUTE
};

// Állapot
Button prevButton = NONE;

// Átlagolt analóg olvasás
int readAnalogAveraged(int pin, int samples = 8) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delay(2); // Kis várakozás a minták között
  }
  return sum / samples;
}

// Gomb olvasása az analóg bemenetről átlagolással
Button readButton() {
  int value = readAnalogAveraged(STEERING_WHEEL_PIN);
  Serial.print("Analog read (avg): ");
  Serial.println(value);
  for (int i = 1; i <= MUTE; ++i) {
    if (value >= buttonRanges[i].minVal && value <= buttonRanges[i].maxVal) {
      return static_cast<Button>(i);
    }
  }
  return NONE;
}

// Gomb esemény kezelése
void handleButton(Button btn) {
  digitalPotWrite(buttonActions[NONE].potValue); // reset
  if (btn != NONE) {
    digitalPotWrite(buttonActions[btn].potValue);
    Serial.println(buttonActions[btn].label);
  }
}

void setup() {
  pinMode(CS_PIN, OUTPUT);
  pinMode(STEERING_WHEEL_PIN, INPUT);
  Serial.begin(9600);
  SPI.begin();
  delay(100);
}

void loop() {
  Button currButton = readButton();
  if (currButton != prevButton) {
    delay(10); // debounce
    Button checkButton = readButton();
    if (currButton == checkButton) {
      prevButton = currButton;
      handleButton(currButton);
    }
  }
  delay(25);
}

// MCP41100 vezérlése
void digitalPotWrite(int value) {
  digitalWrite(CS_PIN, LOW);
  SPI.transfer(MCP41100_ADDRESS);
  SPI.transfer(value);
  digitalWrite(CS_PIN, HIGH);
}
