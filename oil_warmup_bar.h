#ifndef OIL_WARMUP_BAR_H
#define OIL_WARMUP_BAR_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

extern Adafruit_ST7789 tft;

#ifdef HW_V2
// Geometry configuration (vertical pill on right side of oilTempUI for 420x116)
const int WARMUP_BOX_X = 402;
const int WARMUP_BOX_Y = 8;
const int WARMUP_BOX_W = 12;
const int WARMUP_BOX_H = 44;
#else
// Geometry configuration (vertical pill on the right side of oilTempUI: X=159, Y=35, W=155, H=56)
const int WARMUP_BOX_X = 300;
const int WARMUP_BOX_Y = 39;
const int WARMUP_BOX_W = 12;
const int WARMUP_BOX_H = 48;
#endif

// Vertical pill progress bar (12px wide, slightly thicker than 9px)
const int WARMUP_BAR_W = WARMUP_BOX_W;
const int WARMUP_BAR_H = WARMUP_BOX_H;
const int WARMUP_BAR_X = WARMUP_BOX_X;
const int WARMUP_BAR_Y = WARMUP_BOX_Y;
const uint16_t WARMUP_BG_COLOR = 0x0800; // Matches oilTempUI COLOR_DARK_ORANGE

// Temperature thresholds
const float TEMP_BAR_START  = -5.0; // Starts filling at -5°C
const float TEMP_COLD_MAX   = 40.0; // Below 40°C: Blue (Cold)
const float TEMP_WARM_MAX   = 60.0; // 40°C - 60°C: YELLOW/AMBER (Warming up)
const float TEMP_FULL_READY = 75.0; // 75°C: Progress bar reaches 100% full
const float TEMP_OVERHEAT   = 125.0; // 125°C+: Red Overheat warning

// Charging threshold: alternator active voltage is typically > 13.2V
const float CHARGING_THRESHOLD = 13.0f;

enum WarmupState {
  STATE_UNKNOWN,
  STATE_COLD,
  STATE_WARMING,
  STATE_READY,
  STATE_HOT,
  STATE_DISCONNECTED
};

inline void drawOilWarmupBar(float currentTemp, bool isDisconnected, float batteryVoltage) {
  static float lastDrawnTemp = -999.0;
  static WarmupState currentState = STATE_UNKNOWN;
  static WarmupState lastDrawnState = STATE_UNKNOWN;
  static bool firstClearDone = false;
  static bool wasActive = false;

  // --- ENGINE NOT RUNNING / NOT CHARGING CHECK ---
  // If the engine is off (voltage resting below ~13.0V), hide/clear the warmup bar box
  if (batteryVoltage < CHARGING_THRESHOLD) {
    if (wasActive || !firstClearDone) {
      tft.fillRect(WARMUP_BOX_X, WARMUP_BOX_Y, WARMUP_BOX_W, WARMUP_BOX_H, WARMUP_BG_COLOR);
      wasActive = false;
      firstClearDone = true;
    }
    return; // Exit early, keeping the box hidden
  }

  // Engine is running / charging
  if (!wasActive || !firstClearDone) {
    tft.fillRect(WARMUP_BOX_X, WARMUP_BOX_Y, WARMUP_BOX_W, WARMUP_BOX_H, WARMUP_BG_COLOR);
    lastDrawnTemp = -999.0f;
    lastDrawnState = STATE_UNKNOWN;
    wasActive = true;
    firstClearDone = true;
  }

  // Determine State with Hysteresis (prevents rapid color flickering at boundary temps)
  if (isDisconnected || currentTemp <= -900.0) {
    currentState = STATE_DISCONNECTED;
  } else {
    switch (currentState) {
      case STATE_DISCONNECTED:
      case STATE_UNKNOWN:
        if (currentTemp < TEMP_COLD_MAX) currentState = STATE_COLD;
        else if (currentTemp < TEMP_WARM_MAX) currentState = STATE_WARMING;
        else if (currentTemp < TEMP_OVERHEAT) currentState = STATE_READY;
        else currentState = STATE_HOT;
        break;

      case STATE_COLD:
        if (currentTemp >= TEMP_COLD_MAX) currentState = STATE_WARMING;
        break;

      case STATE_WARMING:
        if (currentTemp < (TEMP_COLD_MAX - 1.5)) currentState = STATE_COLD;
        else if (currentTemp >= TEMP_WARM_MAX) currentState = STATE_READY;
        break;

      case STATE_READY:
        if (currentTemp < (TEMP_WARM_MAX - 1.5)) currentState = STATE_WARMING;
        else if (currentTemp >= TEMP_OVERHEAT) currentState = STATE_HOT;
        break;

      case STATE_HOT:
        if (currentTemp < (TEMP_OVERHEAT - 2.0)) currentState = STATE_READY;
        break;
    }
  }

  // Set colors based on stable state
  uint16_t barColor;
  switch (currentState) {
    case STATE_COLD:
      barColor = 0x055a;
      break;
    case STATE_WARMING:
      barColor = 0xbd83; // Warm amber
      break;
    case STATE_READY:
      barColor = 0x0400; // OEM green
      break;
    case STATE_HOT:
      barColor = 0x9041; // Dark red warning
      break;
    case STATE_DISCONNECTED:
    default:
      barColor = 0x4208; // Dim gray
      break;
  }

  // Redraw only when temp changes by >= 1°C or when state flips
  if (abs(currentTemp - lastDrawnTemp) < 1.0 && currentState == lastDrawnState) {
    return;
  }
  lastDrawnTemp = currentTemp;
  lastDrawnState = currentState;

  // Draw pill outline with rounded corners
  tft.drawRoundRect(WARMUP_BAR_X, WARMUP_BAR_Y, WARMUP_BAR_W, WARMUP_BAR_H, 4, barColor);

  // Calculate vertical fill (bottom -> top, maps TEMP_BAR_START -> TEMP_FULL_READY to 0% -> 100%)
  int innerW = WARMUP_BAR_W - 4;
  int innerH = WARMUP_BAR_H - 4;
  int fillH = 0;

  if (!isDisconnected && currentTemp > -900.0) {
    float progress = (currentTemp - TEMP_BAR_START) / (TEMP_FULL_READY - TEMP_BAR_START);
    if (progress < 0.0) progress = 0.0;
    if (progress > 1.0) progress = 1.0;
    fillH = (int)(progress * innerH);
  }

  // Clear unfilled top portion
  int emptyH = innerH - fillH;
  if (emptyH > 0) {
    tft.fillRect(WARMUP_BAR_X + 2, WARMUP_BAR_Y + 2, innerW, emptyH, WARMUP_BG_COLOR);
  }
  // Draw active filled bottom portion
  if (fillH > 0) {
    tft.fillRect(WARMUP_BAR_X + 2, WARMUP_BAR_Y + 2 + emptyH, innerW, fillH, barColor);
  }
}

#endif
