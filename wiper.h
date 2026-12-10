#ifndef WIPER_H
#define WIPER_H

#include <Arduino.h>
#include <Adafruit_ST7789.h>
#include "wiper_icon.h"

extern Adafruit_ST7789 tft;

// --- HARDWARE PINS (Leave -1 until custom board GPIO pins are assigned) ---
#define WIPER_IN_PIN   -1   // TODO: Set wiper stalk input GPIO pin
#define WIPER_OUT_PIN  -1   // TODO: Set P-MOSFET gate/driver output GPIO pin

// Signal & P-MOSFET Output Logic
#define WIPER_ACTIVE_IN  LOW   // Input active level (INPUT_PULLUP -> LOW when triggered)
#define WIPER_OUT_ON     HIGH  // Output active level (flip to LOW if driving P-MOSFET gate directly)
#define WIPER_OUT_OFF    LOW   // Output idle level

// --- TIMING CONFIGURATIONS (Adjustable) ---
const unsigned long WIPER_DEBOUNCE_MS       = 40;     // Input debounce time
const unsigned long WIPER_TAP_WINDOW_MS     = 850;    // Window for double (15s) or triple (20s) tap (< 1s)
const unsigned long WIPER_REENABLE_GUARD_MS = 700;    // Cooldown after single-tap OFF before re-arming
const unsigned long WIPER_INTERVAL_15S      = 15000;  // Double-tap interval (15 seconds)
const unsigned long WIPER_INTERVAL_20S      = 20000;  // Triple-tap interval (20 seconds)
const unsigned long WIPER_PULSE_MS          = 180;    // Pulse duration to trigger 1 wipe
const unsigned long WIPER_POST_BLANK_MS     = 80;     // Ignore input briefly after self-pulse ends

enum WiperIntervalMode {
  WIPER_MODE_OFF,
  WIPER_MODE_15S,
  WIPER_MODE_20S
};

static WiperIntervalMode currentWiperMode = WIPER_MODE_OFF;

inline void setupWiper() {
  if (WIPER_IN_PIN >= 0) {
    pinMode(WIPER_IN_PIN, INPUT_PULLUP);
  }
  if (WIPER_OUT_PIN >= 0) {
    pinMode(WIPER_OUT_PIN, OUTPUT);
    digitalWrite(WIPER_OUT_PIN, WIPER_OUT_OFF);
  }
}

inline WiperIntervalMode getWiperMode() {
  return currentWiperMode;
}

inline void handleWiper() {
  if (WIPER_IN_PIN < 0) return;

  static bool lastRawState              = false;
  static bool debouncedState            = false;
  static unsigned long lastDebounceTime = 0;

  static uint8_t tapCount               = 0;
  static unsigned long firstTapTime     = 0;
  static unsigned long turnedOffTime    = 0;

  static unsigned long lastWipeTime     = 0;
  static bool pulseActive               = false;
  static unsigned long pulseStartTime   = 0;
  static unsigned long pulseEndTime     = 0;

  unsigned long now = millis();

  // 1. Handle active wipe output pulse (non-blocking)
  if (pulseActive) {
    if (now - pulseStartTime >= WIPER_PULSE_MS) {
      pulseActive = false;
      pulseEndTime = now;
      if (WIPER_OUT_PIN >= 0) {
        digitalWrite(WIPER_OUT_PIN, WIPER_OUT_OFF);
      }
    }
    lastRawState = false;
    debouncedState = false;
    lastDebounceTime = now;
    return;
  }

  // Blank input briefly after self-pulse ends
  if (pulseEndTime != 0 && (now - pulseEndTime) < WIPER_POST_BLANK_MS) {
    lastRawState = false;
    debouncedState = false;
    lastDebounceTime = now;
    return;
  }

  // 2. Debounce stalk input
  bool rawActive = (digitalRead(WIPER_IN_PIN) == WIPER_ACTIVE_IN);
  if (rawActive != lastRawState) {
    lastDebounceTime = now;
    lastRawState = rawActive;
  }

  if ((now - lastDebounceTime) >= WIPER_DEBOUNCE_MS) {
    // Rising edge of tap (idle -> active)
    if (rawActive && !debouncedState) {
      if (currentWiperMode != WIPER_MODE_OFF) {
        // Active in 15s or 20s mode -> single tap turns OFF immediately
        currentWiperMode = WIPER_MODE_OFF;
        pulseActive = false;
        tapCount = 0;
        turnedOffTime = now;
        if (WIPER_OUT_PIN >= 0) {
          digitalWrite(WIPER_OUT_PIN, WIPER_OUT_OFF);
        }
      } else if ((now - turnedOffTime) >= WIPER_REENABLE_GUARD_MS) {
        // Currently OFF -> count taps within window
        if (tapCount == 0 || (now - firstTapTime) > WIPER_TAP_WINDOW_MS) {
          tapCount = 1;
          firstTapTime = now;
        } else {
          tapCount++;
          if (tapCount == 3) {
            currentWiperMode = WIPER_MODE_20S;
            lastWipeTime = now;
            tapCount = 0;
          }
        }
      }
    }
    debouncedState = rawActive;
  }

  // 3. Evaluate double-tap once the tap window closes
  if (tapCount > 0 && (now - firstTapTime) > WIPER_TAP_WINDOW_MS) {
    if (tapCount == 2) {
      currentWiperMode = WIPER_MODE_15S;
      lastWipeTime = now;
    }
    tapCount = 0;
  }

  // 4. Trigger periodic wipe when an interval mode is active
  if (currentWiperMode != WIPER_MODE_OFF) {
    unsigned long intervalMs = (currentWiperMode == WIPER_MODE_15S)
                                 ? WIPER_INTERVAL_15S
                                 : WIPER_INTERVAL_20S;

    if ((now - lastWipeTime) >= intervalMs) {
      lastWipeTime = now;
      pulseActive = true;
      pulseStartTime = now;
      if (WIPER_OUT_PIN >= 0) {
        digitalWrite(WIPER_OUT_PIN, WIPER_OUT_ON);
      }
    }
  }
}

// Renders the wiper icon when 15s or 20s mode is active, or erases it when off
inline void drawWiperIcon(int x, int y) {
  static WiperIntervalMode lastDrawnMode = WIPER_MODE_OFF;

  if (currentWiperMode != lastDrawnMode) {
    bool isActive = (currentWiperMode != WIPER_MODE_OFF);
    for (int yIdx = 0; yIdx < WIPER_HEIGHT; yIdx++) {
      for (int xIdx = 0; xIdx < WIPER_WIDTH; xIdx++) {
        uint16_t color = pgm_read_word(&Wiper_Icon[yIdx * WIPER_WIDTH + xIdx]);
        if (color != 0x0000) {
          tft.drawPixel(x + xIdx, y + yIdx, isActive ? color : ST77XX_BLACK);
        }
      }
    }
    lastDrawnMode = currentWiperMode;
  }
}

#endif
