#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

// Default to HW_V1 if neither HW_V1 nor HW_V2 is passed via build flags
#if !defined(HW_V1) && !defined(HW_V2)
#define HW_V1
#endif

#ifdef HW_V1
  // --- V1 HARDWARE (320x170 ST7789) ---
  #define SCREEN_WIDTH   320
  #define SCREEN_HEIGHT  170

  #define TFT_CS         0
  #define TFT_RST        16
  #define TFT_DC         4
  #define TFT_MOSI       21
  #define TFT_SCLK       23
  #define TFT_BL_PIN     2

  #define VOLT_PIN          32
  #define OIL_TEMP_PIN      33
  #define POT_PIN           39
  #define PIN_ABBLENDLICHT  36
  #define CRUISE_IN_PIN     5

  #define PIN_IN1_LEFT_SW   19
  #define PIN_IN2_RIGHT_SW  18
  #define PIN_RELAY_LEFT    27
  #define PIN_RELAY_RIGHT   14

  #define WIPER_IN_PIN      -1
  #define WIPER_OUT_PIN     -1
#endif

#ifdef HW_V2
  // --- V2 HARDWARE (420x116 NV3006B) ---
  #define SCREEN_WIDTH   420
  #define SCREEN_HEIGHT  116

  #define TFT_RST        4
  #define TFT_CS         5
  #define TFT_DC         16
  #define TFT_BL_PIN     17
  #define TFT_SCLK       18
  #define TFT_MOSI       23

  #define OIL_TEMP_PIN      32
  #define VOLT_PIN          33
  #define POT_PIN           27
  #define PIN_ABBLENDLICHT  25  // Digital INPUT_PULLUP (LOW = active)
  #define CRUISE_IN_PIN     26  // Digital INPUT_PULLUP (LOW = active)

  #define PIN_IN1_LEFT_SW   21  // Digital INPUT_PULLUP (LOW = active)
  #define PIN_IN2_RIGHT_SW  22  // Digital INPUT_PULLUP (LOW = active)
  #define PIN_RELAY_LEFT    13
  #define PIN_RELAY_RIGHT   14

  #define WIPER_IN_PIN      19  // Digital INPUT_PULLUP (LOW = active)
  #define WIPER_OUT_PIN     15
#endif

#endif // BOARD_CONFIG_H
