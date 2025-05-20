/*
  Original code: https://www.instructables.com/Digital-Potentiometer-MCP41100-and-Arduino/
  and https://forum.arduino.cc/t/steering-wheel-remote-audio-control/223878/6
  
  This code used to control the digital potentiometer
  MCP41100-E/P connected to  arduino Board.
  CS    >>> D10
  SCLK  >>> D13
  DI    >>> D11
  PBO, Audio jack GND   >>> GND
  PW0   >>> Pioneer radio over jack tip.
  5v    >>> Car's steering wheel input cable.
  A4    >>> Car's steering wheel output cable.
*/






#include <SPI.h>

// === CONFIGURATION ===
#define DEBUG_MODE 1  // Set to 1 for debug output, 0 for production

constexpr uint8_t CS_PIN = 10;
constexpr uint8_t STEERING_WHEEL_PIN = A4;
constexpr uint8_t MCP41XXX_CMD = 0x11;

// === CALIBRATION: Button analog ranges and corresponding pot values ===
struct ButtonConfig {
  uint16_t minADC;
  uint16_t maxADC;
  uint8_t potValue;  // MCP41100 value
  const char* label;
  const char* ohmComment;
};

const ButtonConfig BUTTONS[] = {
  //   min   max   potValue   label             ohm value
  {507, 509, 42,  "Volume Up",    "16kOhm"},
  {510, 511, 62,  "Volume Down",  "24kOhm"},
  {496, 498, 28,  "Previous Track","11kOhm"},
  {502, 505, 21,  "Next Track",   "8kOhm"},
  {487, 487, 4,   "Mode",         "1.6kOhm"},
  {465, 465, 8,   "Mute",         "3kOhm"}
};
constexpr size_t BUTTON_COUNT = sizeof(BUTTONS) / sizeof(BUTTONS[0]);

// === Smoothing ===
constexpr size_t NUM_READINGS = 10;
int readings[NUM_READINGS] = {0};
size_t readIndex = 0;
long total = 0;

// === Debounce ===
const unsigned long debounceDelay = 10; // ms
int prevButtonIdx = -1;
int lastStableButtonIdx = -1;
unsigned long lastDebounceTime = 0;

// === Function Prototypes ===
void initializeSmoothingBuffer();
int getSmoothedAnalog(uint8_t pin);
int detectButtonIdx(int analogValue);
void digitalPotWrite(uint8_t value);
void handleButtonChange(int buttonIdx);
void printDebug(int raw, int smoothed, int buttonIdx);

void setup() {
  pinMode(CS_PIN, OUTPUT);
  pinMode(STEERING_WHEEL_PIN, INPUT);
  Serial.begin(9600);
  SPI.begin();
  initializeSmoothingBuffer();
}

void loop() {
  int rawValue = analogRead(STEERING_WHEEL_PIN);
  int smoothedValue = getSmoothedAnalog(STEERING_WHEEL_PIN);

  int currButtonIdx = detectButtonIdx(smoothedValue);
  printDebug(rawValue, smoothedValue, currButtonIdx);

  unsigned long now = millis();

  if (currButtonIdx != lastStableButtonIdx) {
    lastDebounceTime = now;
    lastStableButtonIdx = currButtonIdx;
  }

  if ((now - lastDebounceTime) > debounceDelay && currButtonIdx != prevButtonIdx) {
    prevButtonIdx = currButtonIdx;
    handleButtonChange(currButtonIdx);
  }
}

// === Function Definitions ===

void initializeSmoothingBuffer() {
  int initial = analogRead(STEERING_WHEEL_PIN);
  total = 0;
  for (size_t i = 0; i < NUM_READINGS; ++i) {
    readings[i] = initial;
    total += initial;
  }
  readIndex = 0;
}

int getSmoothedAnalog(uint8_t pin) {
  total -= readings[readIndex];
  readings[readIndex] = analogRead(pin);
  total += readings[readIndex];
  readIndex = (readIndex + 1) % NUM_READINGS;
  return total / NUM_READINGS;
}

// Returns index of BUTTONS[] if matched, else -1
int detectButtonIdx(int analogValue) {
  for (size_t i = 0; i < BUTTON_COUNT; ++i) {
    if (analogValue >= BUTTONS[i].minADC && analogValue <= BUTTONS[i].maxADC) {
      return i;
    }
  }
  return -1;
}

void digitalPotWrite(uint8_t value) {
  digitalWrite(CS_PIN, LOW);
  SPI.transfer(MCP41XXX_CMD);
  SPI.transfer(value);
  digitalWrite(CS_PIN, HIGH);
}

void handleButtonChange(int buttonIdx) {
  if (buttonIdx >= 0) {
    digitalPotWrite(BUTTONS[buttonIdx].potValue);
    Serial.print(BUTTONS[buttonIdx].label);
    Serial.print(" (");
    Serial.print(BUTTONS[buttonIdx].ohmComment);
    Serial.println(")");
  } else {
    digitalPotWrite(0); // No button pressed
  }
}

void printDebug(int raw, int smoothed, int buttonIdx) {
#if DEBUG_MODE
  Serial.print("Raw: ");
  Serial.print(raw);
  Serial.print(" | Smoothed: ");
  Serial.print(smoothed);
  Serial.print(" | Button: ");
  if (buttonIdx >= 0) {
    Serial.print(BUTTONS[buttonIdx].label);
    Serial.print(" [");
    Serial.print(BUTTONS[buttonIdx].minADC);
    Serial.print("-");
    Serial.print(BUTTONS[buttonIdx].maxADC);
    Serial.print("] ");
    Serial.print(BUTTONS[buttonIdx].ohmComment);
  } else {
    Serial.print("None");
  }
  Serial.println();
#endif
}
