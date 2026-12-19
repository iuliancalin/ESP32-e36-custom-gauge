#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "board_config.h"
#ifdef HW_V2
  #include "nv3006b_display.h"
  #define Adafruit_ST7789 NV3006B_Display
#endif

// Custom Font Libraries
#include "custom_fonts/DS_Digital_Bold12pt7b.h"

// --- COLOR CONFIGURATIONS ---
#define COLOR_DARK_ORANGE        0x0800
#define COLOR_LIGHT_ORANGE       0xfa20
#define COLOR_LIGHT_ORANGE_SMALL 0xfc80

// Modular Segment Architecture
#include "low_beam_icon.h"
#include "Illumination.h"
#include "sensor_parameter.h"
#include "splash_screen.h"
#include "comfort_blinker.h"
#include "cruise_control_icon.h"
#include "cruise_control.h"
#include "battery_icon.h"
#include "oil_icon.h"
#include "oil_warmup_bar.h"
#include "crank_voltage.h"
#include "wiper.h"

// --- HARDWARE PINS ARE DEFINED IN board_config.h ---

// =========================================================================
// --- PERFECT GRID UI LAYOUT (320x170 DISPLAY) ---
// =========================================================================

struct ElementLayout {
  int boxX, boxY, boxW, boxH;
  int offsetX, offsetY; // Position of text RELATIVE to box top-left corner
};

#ifdef HW_V2
// --- TOP ROW (2 Boxes + Divider) for 420x116 ---
const ElementLayout batteryUI = {
  .boxX    = 0,   .boxY    = 4,
  .boxW    = 205, .boxH    = 52,
  .offsetX = 48,  .offsetY = 39
};

const ElementLayout oilTempUI = {
  .boxX    = 211, .boxY    = 4,
  .boxW    = 205, .boxH    = 52,
  .offsetX = 55,  .offsetY = 39
};

const int batteryIconX = batteryUI.boxX + 5;
const int batteryIconY = batteryUI.boxY + 10;

const int oilIconX     = oilTempUI.boxX + 5;
const int oilIconY     = oilTempUI.boxY + 10;

const int dividerX = 207;
const int dividerY = 4;
const int dividerW = 2;
const int dividerH = 52;

// --- BOTTOM ROW (3 Boxes) for 420x116 ---
const ElementLayout bottomLeftUI  = { .boxX = 0,   .boxY = 62, .boxW = 130, .boxH = 50, .offsetX = 0, .offsetY = 0 };
const ElementLayout bottomMidUI   = { .boxX = 145, .boxY = 62, .boxW = 130, .boxH = 50, .offsetX = 0, .offsetY = 0 };
const ElementLayout bottomRightUI = { .boxX = 290, .boxY = 62, .boxW = 130, .boxH = 50, .offsetX = 0, .offsetY = 0 };

const int lowBeamIconX = bottomLeftUI.boxX + 45;
const int lowBeamIconY = bottomLeftUI.boxY + 5;

const int wiperIconX   = (SCREEN_WIDTH - WIPER_WIDTH) / 2;
const int wiperIconY   = bottomMidUI.boxY + 5;

const int cruiseIconX  = bottomRightUI.boxX + 45;
const int cruiseIconY  = bottomRightUI.boxY + 5;
#else
// --- TOP ROW (2 Boxes + Divider) for 320x170 ---
const ElementLayout batteryUI = {
  .boxX    = 0,   .boxY    = 35,  // Main Box Position
  .boxW    = 155, .boxH    = 56,  // Main Box Size
  .offsetX = 46,  .offsetY = 42   // Offset adjusted right to leave room for the battery icon
};

const ElementLayout oilTempUI = {
  .boxX    = 159, .boxY    = 35,  // Main Box Position
  .boxW    = 155, .boxH    = 56,  // Main Box Size
  .offsetX = 55,  .offsetY = 42   // Offset adjusted right to leave room for the oil icon
};

// Icon Positions (Placed inside top boxes on the left side)
const int batteryIconX = batteryUI.boxX + 5;
const int batteryIconY = batteryUI.boxY + 12;

const int oilIconX     = oilTempUI.boxX + 5;
const int oilIconY     = oilTempUI.boxY + 12;

// Top Center Divider (Centered in the 4px gap between top boxes)
const int dividerX = 156;       // Exactly between X=158 and X=162
const int dividerY = 35;        // Aligned with top box Y position
const int dividerW = 2;         // Divider thickness
const int dividerH = 56;        // Matched to top box height (56px)

// --- BOTTOM ROW (3 Boxes) ---
// Grid Math: 3 (margin) + 88 + 4 (gap) + 130 + 4 (gap) + 88 + 3 (margin) = 320px
const ElementLayout bottomLeftUI  = { .boxX = 0,   .boxY = 105, .boxW = 88,  .boxH = 55, .offsetX = 0, .offsetY = 0 };
const ElementLayout bottomMidUI   = { .boxX = 92,  .boxY = 105, .boxW = 130, .boxH = 55, .offsetX = 0, .offsetY = 0 };
const ElementLayout bottomRightUI = { .boxX = 226, .boxY = 105, .boxW = 88,  .boxH = 55, .offsetX = 0, .offsetY = 0 };

// --- ICON RELATIVE POSITIONS ---
// Dynamically anchored to parent box top-left corners
const int lowBeamIconX = bottomLeftUI.boxX + 21;  // Centered inside 93px box
const int lowBeamIconY = bottomLeftUI.boxY + 2;

const int wiperIconX   = (SCREEN_WIDTH - WIPER_WIDTH) / 2;     // Centered on screen
const int wiperIconY   = bottomMidUI.boxY + 2;

const int cruiseIconX  = bottomRightUI.boxX + 21; // Centered inside 93px box
const int cruiseIconY  = bottomRightUI.boxY + 2;
#endif

// Degree Symbol offset relative to Oil Temp text baseline Y
const int degreeOffsetY = -29;  // Ring Y relative to text baseline Y
const int degreeOuterR  = 6;    // Degree ring size
const int degreeInnerR  = 3;    // Degree ring hole size
// =========================================================================

// --- SENSOR & SYSTEM GLOBAL STATES ---
bool sensorDisconnected = false;
int lastPwmDuty = -1;

float lastVoltage = -1.0;
float lastOilTemp = -1.0;
bool lastHeadlightsState = false;
bool firstRun = true;

SPIClass *vspi = new SPIClass(VSPI);
Adafruit_ST7789 tft = Adafruit_ST7789(vspi, TFT_CS, TFT_DC, TFT_RST);

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  setupBlinkers();
  setupWiper();

  pinMode(TFT_BL_PIN, OUTPUT);
  analogWrite(TFT_BL_PIN, 255);
  pinMode(CRUISE_IN_PIN, INPUT_PULLUP);
#ifdef HW_V2
  pinMode(PIN_ABBLENDLICHT, INPUT_PULLUP);
#endif

  vspi->begin(TFT_SCLK, -1, TFT_MOSI, TFT_CS);
  tft.init(SCREEN_HEIGHT, SCREEN_WIDTH);
  tft.setRotation(1);
  tft.invertDisplay(true);
  tft.fillScreen(ST77XX_BLACK);
  renderSplashScreen();
}

void loop() {
  handleComfortBlinkers();
  handleWiper();

  bool headlightsOn = false;
  updateClusterIllumination(lastPwmDuty, headlightsOn);

  float voltage = readVoltage();
  float ntcResistance = readNtcResistance();
  float oilTemp = calculateTemperature(ntcResistance);

  if (!sensorDisconnected && oilTemp != -999.0) {
    oilTemp += TEMP_CALIBRATION_OFFSET;
  }

  // --- STATIC DRAW CANVAS ---
  if (firstRun) {
    tft.fillScreen(ST77XX_BLACK);

    // Top Row Boxes + Divider
    tft.fillRect(batteryUI.boxX, batteryUI.boxY, batteryUI.boxW, batteryUI.boxH, COLOR_DARK_ORANGE);
    tft.fillRect(oilTempUI.boxX, oilTempUI.boxY, oilTempUI.boxW, oilTempUI.boxH, COLOR_DARK_ORANGE);
    tft.fillRect(dividerX, dividerY, dividerW, dividerH, COLOR_LIGHT_ORANGE);

    // Draw static icons ONCE at boot
    drawBatteryIcon(batteryIconX, batteryIconY, COLOR_LIGHT_ORANGE);
    drawOilIcon(oilIconX, oilIconY, COLOR_LIGHT_ORANGE);

    firstRun = false;
  }

  // --- DYNAMIC VOLTAGE UPDATE ---
  if (abs(voltage - lastVoltage) >= 0.1) {
    int clearX = batteryUI.boxX + batteryUI.offsetX;
    int clearW = batteryUI.boxW - batteryUI.offsetX;
    tft.fillRect(clearX, batteryUI.boxY, clearW, batteryUI.boxH, COLOR_DARK_ORANGE);

    tft.setFont(&DS_Digital_Bold12pt7b);
    tft.setTextColor(COLOR_LIGHT_ORANGE);

    tft.setCursor(clearX, batteryUI.boxY + batteryUI.offsetY);
    tft.print(voltage, 1);

    lastVoltage = voltage;
  }

  // --- DYNAMIC TEMPERATURE UPDATE ---
  if (abs(oilTemp - lastOilTemp) >= 1.0) {
    int clearX = oilTempUI.boxX + oilTempUI.offsetX;
    int clearW = oilTempUI.boxW - oilTempUI.offsetX - 17; // Leave room for right-side 12px warmup pill
    tft.fillRect(clearX, oilTempUI.boxY, clearW, oilTempUI.boxH, COLOR_DARK_ORANGE);

    tft.setFont(&DS_Digital_Bold12pt7b);
    tft.setTextColor(COLOR_LIGHT_ORANGE);

    int textX = clearX;
    int textY = oilTempUI.boxY + oilTempUI.offsetY;

    tft.setCursor(textX, textY);

    // Print temperature or error string
    if (sensorDisconnected || oilTemp == -999.0) {
      tft.print("--");
    } else {
      tft.print(oilTemp, 0);

      // Dynamic X position: automatically locks to the end of printed text
      int degreeX = tft.getCursorX() + 14;
      int degreeY = textY + degreeOffsetY;

      // Draw degree ring
      tft.fillCircle(degreeX, degreeY, degreeOuterR, COLOR_LIGHT_ORANGE);
      tft.fillCircle(degreeX, degreeY, degreeInnerR, COLOR_DARK_ORANGE);
    }

    lastOilTemp = oilTemp;
  }

  // --- DYNAMIC HEADLIGHT ICON UPDATE ---
  if (headlightsOn != lastHeadlightsState) {
    drawLowBeamIcon(lowBeamIconX, lowBeamIconY, headlightsOn);
    lastHeadlightsState = headlightsOn;
  }

  // --- DYNAMIC CRUISE CONTROL ICON UPDATE ---
  bool cruiseActive = (digitalRead(CRUISE_IN_PIN) == LOW);
  drawCruiseIcon(cruiseIconX, cruiseIconY, cruiseActive);

  // --- DYNAMIC OIL WARM-UP BAR ---
  drawOilWarmupBar(oilTemp, sensorDisconnected, voltage);

  // --- DYNAMIC CRANK VOLTAGE / WIPER ICON (bottomMidUI) ---
  bool crankActive = updateCrankDetection(voltage);
  if (crankActive) {
    drawCrankVoltage();
  } else {
    drawWiperIcon(wiperIconX, wiperIconY);
  }

  delay(10);
}