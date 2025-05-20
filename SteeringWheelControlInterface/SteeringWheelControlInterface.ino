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

// --- Pin Definitions ---
constexpr uint8_t CS_PIN = 10;
constexpr uint8_t STEERING_WHEEL_PIN = A4;
constexpr uint8_t MCP41XXX_CMD = 0x11;

// --- Button Codes ---
enum Button : uint8_t {
  NONE = 0,
  VOL_UP,
  VOL_DN,
  PREV_TR,
  NEXT_TR,
  MODE,
  MUTE
};

// --- Button Analog Ranges ---
struct ButtonRange {
  uint16_t min;
  uint16_t max;
  Button code;
};

const ButtonRange BUTTON_RANGES[] = {
  {507, 509, VOL_UP},
  {510, 511, VOL_DN},
  {496, 498, PREV_TR},
  {502, 505, NEXT_TR},
  {487, 487, MODE},
  {465, 465, MUTE}
};
constexpr size_t BUTTON_COUNT = sizeof(BUTTON_RANGES) / sizeof(BUTTON_RANGES[0]);

// --- MCP41100 Potentiometer Values for Each Button ---
constexpr uint8_t POT_VALUES[] = {
  0,    // NONE
  42,   // VOL_UP (16k)
  62,   // VOL_DN (24k)
  28,   // PREV_TR (11k)
  21,   // NEXT_TR (8k)
  4,    // MODE (1.6k)
  8     // MUTE (3k)
};

// --- Button Labels for Serial Output ---
const char* const BUTTON_LABELS[] = {
  "None",
  "Volume Up",
  "Volume Down",
  "Previous Track",
  "Next Track",
  "Mode",
  "Mute"
};

// --- Globals ---
Button prevButton = NONE;

// --- Function Prototypes ---
Button detectButton();
void digitalPotWrite(uint8_t value);

void setup() {
  pinMode(CS_PIN, OUTPUT);
  pinMode(STEERING_WHEEL_PIN, INPUT);
  Serial.begin(9600);
  SPI.begin();
  delay(100);
}

void loop() {
  Button currButton = detectButton();
  if (currButton != prevButton) {
    delay(10); // Debounce
    currButton = detectButton();
    if (currButton != prevButton) {
      prevButton = currButton;
      digitalPotWrite(POT_VALUES[currButton]);
      if (currButton != NONE) {
        Serial.println(BUTTON_LABELS[currButton]);
      }
    }
  }
  delay(25); // Polling interval
}

// --- Detect which button is pressed based on analog value ---
Button detectButton() {
  int analogValue = analogRead(STEERING_WHEEL_PIN);
  for (size_t i = 0; i < BUTTON_COUNT; ++i) {
    if (analogValue >= BUTTON_RANGES[i].min && analogValue <= BUTTON_RANGES[i].max) {
      return BUTTON_RANGES[i].code;
    }
  }
  return NONE;
}

// --- Write to the MCP41100 digital potentiometer ---
void digitalPotWrite(uint8_t value) {
  digitalWrite(CS_PIN, LOW);
  SPI.transfer(MCP41XXX_CMD);
  SPI.transfer(value);
  digitalWrite(CS_PIN, HIGH);
}
