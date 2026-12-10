#ifndef WIPER_ICON_H
#define WIPER_ICON_H

#include <Arduino.h>
#include <Adafruit_ST7789.h>

// This tells the compiler your screen object exists in the main file
extern Adafruit_ST7789 tft;

// Icon Dimensions (Adjust these if you change your image size!)
const uint16_t WIPER_WIDTH  = 40;
const uint16_t WIPER_HEIGHT = 40;

// Wiper Icon Data (RGB565, 0x0000 = transparent)
// Replace { 0 } with your generated green icon array (40x40 = 1600 values)
const uint16_t Wiper_Icon[WIPER_WIDTH * WIPER_HEIGHT] PROGMEM = { 0 };

#endif
