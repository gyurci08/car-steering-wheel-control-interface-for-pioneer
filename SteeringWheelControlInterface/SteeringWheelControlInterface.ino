#include <SPI.h>

// --- CONFIGURABLES ---
#define DEBUG_MODE 1  // Set to 1 to enable debug output, 0 to disable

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

// --- Smoothing Config ---
constexpr size_t NUM_READINGS = 10;
int readings[NUM_READINGS] = {0};
size_t readIndex = 0;
long total = 0;

// --- Debounce Config ---
const unsigned long debounceDelay = 10; // ms

// --- State ---
Button prevButton = NONE;
Button lastStableButton = NONE;
unsigned long lastDebounceTime = 0;

// --- Function Prototypes ---
Button detectButton(int analogValue);
void digitalPotWrite(uint8_t value);
int getSmoothedAnalog(uint8_t pin);

void setup() {
  pinMode(CS_PIN, OUTPUT);
  pinMode(STEERING_WHEEL_PIN, INPUT);
  Serial.begin(9600);
  SPI.begin();

  // Initialize smoothing buffer
  int initial = analogRead(STEERING_WHEEL_PIN);
  for (size_t i = 0; i < NUM_READINGS; ++i) {
    readings[i] = initial;
    total += initial;
  }
  delay(100);
}

void loop() {
  // --- Analog Input Smoothing ---
  total -= readings[readIndex];
  readings[readIndex] = analogRead(STEERING_WHEEL_PIN);
  total += readings[readIndex];
  readIndex = (readIndex + 1) % NUM_READINGS;
  int smoothedValue = total / NUM_READINGS;

#if DEBUG_MODE
  Serial.print("Raw analog: "); Serial.print(readings[(readIndex + NUM_READINGS - 1) % NUM_READINGS]);
  Serial.print(" | Smoothed: "); Serial.println(smoothedValue);
#endif

  // --- Button Detection & Non-blocking Debounce ---
  Button currButton = detectButton(smoothedValue);
  unsigned long now = millis();

  if (currButton != lastStableButton) {
    lastDebounceTime = now;
    lastStableButton = currButton;
  }

  if ((now - lastDebounceTime) > debounceDelay && currButton != prevButton) {
    prevButton = currButton;
    digitalPotWrite(POT_VALUES[currButton]);
    if (currButton != NONE) {
      Serial.println(BUTTON_LABELS[currButton]);
    }
  }
  // No blocking delay here!
}

// --- Detect which button is pressed based on analog value ---
Button detectButton(int analogValue) {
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
