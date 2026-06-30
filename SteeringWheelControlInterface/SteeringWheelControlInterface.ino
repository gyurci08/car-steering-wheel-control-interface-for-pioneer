/*
  Steering wheel control interface for Pioneer head units.

  Reads a resistive steering-wheel remote (Mazda 6 GG) on an analog pin and
  drives an MCP41100 digital potentiometer over SPI into the Pioneer wired
  remote input.

  Original references:
    https://www.instructables.com/Digital-Potentiometer-MCP41100-and-Arduino/
    https://forum.arduino.cc/t/steering-wheel-remote-audio-control/223878/6

  Wiring (MCP41100-E/P):
    CS    >>> D10
    SCLK  >>> D13
    DI    >>> D11
    PB0, audio jack GND   >>> GND
    PW0   >>> Pioneer radio over jack tip.
    5V    >>> Car's steering wheel input cable.
    A4    >>> Car's steering wheel output cable.

  Behavior:
    - Median sampling + stability debounce reject noise and false positives.
    - VOL_UP / VOL_DN hold the resistance while pressed so the head unit steps
      volume continuously (auto-repeat).
    - PREV / NEXT / MODE / MUTE fire a single momentary pulse per press and stay
      locked until the button is physically released (no accidental repeat).
    - Non-blocking millis() state machine (no delay() in the main loop).

  Calibration:
    Set DEBUG_CALIBRATION to 1, flash, and open the Serial Monitor @ 9600. The
    sketch streams the median ADC value with running min/max/avg and the matched
    button name. Press each button and read off the stable center, then update
    the BUTTONS table below. Set DEBUG_CALIBRATION back to 0 for normal use.
*/

#include <SPI.h>

// ---------------------------------------------------------------------------
// Configuration
// ---------------------------------------------------------------------------

#define DEBUG_CALIBRATION 0   // 1 = stream raw ADC for calibration, 0 = normal

// Hardware
const uint8_t  CS_PIN        = 10;     // MCP41100 chip select
const uint8_t  STEERING_PIN  = A4;     // steering-wheel remote analog input
const uint8_t  POT_ADDRESS   = 0x11;   // MCP41100 write-to-pot command byte

// Timing / sampling tunables (milliseconds)
const uint8_t  SAMPLE_COUNT       = 5;    // analog samples per reading (median)
const uint16_t DEBOUNCE_MS        = 30;   // a reading must hold this long to count
const uint16_t PULSE_MS           = 120;  // single-fire command pulse width
const uint16_t REPEAT_DELAY_MS    = 400;  // hold time before volume starts repeating
const uint16_t REPEAT_INTERVAL_MS = 150;  // volume repeat tick interval
const uint16_t LOOP_MS            = 5;    // main loop tick interval
const uint16_t CAL_REPORT_MS      = 200;  // calibration report interval

// ---------------------------------------------------------------------------
// Button table
// ---------------------------------------------------------------------------
// center/tolerance are ADC counts (0..1023). The ladder is tightly packed
// (VOL_UP 1008 vs VOL_DN 1016 = 8 counts apart), so tolerance is kept small and
// median sampling carries the noise rejection. potValue is the MCP41100 wiper
// value the Pioneer unit expects. repeats=true only for the volume buttons.

#define NONE (-1)

struct Button {
  const char* name;
  int         center;
  int         tolerance;
  byte        potValue;
  bool        repeats;
};

const Button BUTTONS[] = {
  { "VOL_UP",   1008, 3, 42, true  },  // ~16 kOhm
  { "VOL_DN",   1016, 3, 62, true  },  // ~24 kOhm
  { "PREV_TR",   967, 3, 28, false },  // ~11.25 kOhm
  { "NEXT_TR",   992, 3, 21, false },  // ~8.2 kOhm
  { "MODE",      925, 3,  4, false },  // ~1.2 kOhm
  { "MUTE",      847, 3,  8, false },  // ~3.5 kOhm
};
const int BUTTON_COUNT = sizeof(BUTTONS) / sizeof(BUTTONS[0]);

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------

int           candidate     = NONE;  // last classified reading (pre-debounce)
unsigned long candidateSince = 0;     // when candidate first appeared
int           confirmed     = NONE;  // debounced, accepted button

unsigned long pressedAt     = 0;      // when the current press was confirmed
unsigned long lastRepeatAt  = 0;      // last volume repeat tick
bool          pulseActive   = false;  // single-fire pulse currently applied
unsigned long pulseStartedAt = 0;     // when the single-fire pulse started

unsigned long lastLoopAt    = 0;

// ---------------------------------------------------------------------------
// Logging
// ---------------------------------------------------------------------------

#define LOG(x)   Serial.print(x)
#define LOGLN(x) Serial.println(x)

// ---------------------------------------------------------------------------
// MCP41100 driver
// ---------------------------------------------------------------------------

void digitalPotWrite(byte value) {
  digitalWrite(CS_PIN, LOW);
  SPI.transfer(POT_ADDRESS);
  SPI.transfer(value);
  digitalWrite(CS_PIN, HIGH);
}

// ---------------------------------------------------------------------------
// Sampling & classification
// ---------------------------------------------------------------------------

// Read SAMPLE_COUNT samples and return the median (insertion sort, tiny array).
int readMedian() {
  int samples[SAMPLE_COUNT];
  for (uint8_t i = 0; i < SAMPLE_COUNT; i++) {
    samples[i] = analogRead(STEERING_PIN);
  }
  for (uint8_t i = 1; i < SAMPLE_COUNT; i++) {
    int key = samples[i];
    int j = i - 1;
    while (j >= 0 && samples[j] > key) {
      samples[j + 1] = samples[j];
      j--;
    }
    samples[j + 1] = key;
  }
  return samples[SAMPLE_COUNT / 2];
}

// Return the index of the nearest button within tolerance, or NONE.
int classify(int raw) {
  int best = NONE;
  int bestDist = 0;
  for (int i = 0; i < BUTTON_COUNT; i++) {
    int dist = abs(raw - BUTTONS[i].center);
    if (dist <= BUTTONS[i].tolerance && (best == NONE || dist < bestDist)) {
      best = i;
      bestDist = dist;
    }
  }
  return best;
}

// ---------------------------------------------------------------------------
// Command actions
// ---------------------------------------------------------------------------

void applyPress(int idx) {
  const Button& b = BUTTONS[idx];
  digitalPotWrite(b.potValue);
  LOG(">> "); LOGLN(b.name);

  if (b.repeats) {
    pressedAt    = millis();
    lastRepeatAt = pressedAt;
  } else {
    // Momentary pulse. Stays locked until release because `confirmed` does
    // not change while the button is held, so applyPress() cannot re-run.
    pulseActive    = true;
    pulseStartedAt = millis();
  }
}

void releaseAll() {
  digitalPotWrite(0);
  if (confirmed != NONE) {
    LOG("<< released ("); LOG(BUTTONS[confirmed].name); LOGLN(")");
  }
  pulseActive = false;
}

// ---------------------------------------------------------------------------
// Calibration reporting
// ---------------------------------------------------------------------------

#if DEBUG_CALIBRATION
unsigned long lastCalAt = 0;
int  calMin = 1023, calMax = 0;
long calSum = 0;
int  calN   = 0;

void calibrationTick(int raw, int idx) {
  if (raw < calMin) calMin = raw;
  if (raw > calMax) calMax = raw;
  calSum += raw;
  calN++;

  unsigned long now = millis();
  if (now - lastCalAt < CAL_REPORT_MS) return;
  lastCalAt = now;

  int avg = calN ? (int)(calSum / calN) : raw;
  LOG("raw=");  LOG(raw);
  LOG("  min="); LOG(calMin);
  LOG(" max=");  LOG(calMax);
  LOG(" avg=");  LOG(avg);
  LOG("  -> ");  LOGLN(idx == NONE ? "NONE" : BUTTONS[idx].name);

  calMin = 1023; calMax = 0; calSum = 0; calN = 0;
}
#endif

// ---------------------------------------------------------------------------
// Arduino entry points
// ---------------------------------------------------------------------------

void setup() {
  pinMode(CS_PIN, OUTPUT);
  pinMode(STEERING_PIN, INPUT);
  Serial.begin(9600);
  SPI.begin();
  digitalPotWrite(0);   // start with the pot open (no command)
#if DEBUG_CALIBRATION
  LOGLN("== CALIBRATION MODE: press each button, read off the centers ==");
#else
  LOGLN("== Steering wheel control ready ==");
#endif
}

void loop() {
  unsigned long now = millis();
  if (now - lastLoopAt < LOOP_MS) return;
  lastLoopAt = now;

  int raw = readMedian();
  int c   = classify(raw);

#if DEBUG_CALIBRATION
  calibrationTick(raw, c);
  return;   // calibration mode does not send commands
#endif

  // Debounce: a classification must stay stable for DEBOUNCE_MS.
  if (c != candidate) {
    candidate      = c;
    candidateSince = now;
    return;
  }
  if (now - candidateSince < DEBOUNCE_MS) {
    return;   // not stable long enough yet
  }

  // candidate is now stable -> it is the confirmed reading.
  if (c != confirmed) {
    // Transition.
    if (confirmed != NONE) {
      releaseAll();             // previous button released
    }
    confirmed = c;
    if (c != NONE) {
      applyPress(c);            // new button pressed
    }
    return;
  }

  // confirmed unchanged -> handle hold behavior.
  if (confirmed == NONE) return;

  const Button& b = BUTTONS[confirmed];

  if (b.repeats) {
    // Volume: resistance stays applied; emit repeat ticks after the delay.
    if (now - pressedAt >= REPEAT_DELAY_MS &&
        now - lastRepeatAt >= REPEAT_INTERVAL_MS) {
      lastRepeatAt = now;
      LOG("   "); LOG(b.name); LOGLN(" (repeat)");
    }
  } else if (pulseActive && now - pulseStartedAt >= PULSE_MS) {
    // Single-fire pulse expired: open the pot but stay locked until release.
    digitalPotWrite(0);
    pulseActive = false;
  }
}
