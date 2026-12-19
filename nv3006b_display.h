#ifndef NV3006B_DISPLAY_H
#define NV3006B_DISPLAY_H

// Prevent Adafruit_ST7789.h from redefining class when Adafruit_ST7789 is aliased to NV3006B_Display
#define _ADAFRUIT_ST7789_H_

#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>

// Color compatibility with ST7789
#ifndef ST77XX_BLACK
#define ST77XX_BLACK 0x0000
#define ST77XX_WHITE 0xFFFF
#define ST77XX_RED   0xF800
#endif

// Lightweight Adafruit_GFX wrapper for 116x420 NV3006B 4-wire SPI display
class NV3006B_Display : public Adafruit_GFX {
public:
  NV3006B_Display(SPIClass *spi, int8_t cs, int8_t dc, int8_t rst)
    : Adafruit_GFX(116, 420), _spi(spi), _cs(cs), _dc(dc), _rst(rst) {}

  void init(uint16_t w, uint16_t h) {
    (void)w; (void)h;
    pinMode(_cs, OUTPUT);
    pinMode(_dc, OUTPUT);
    digitalWrite(_cs, HIGH);
    if (_rst >= 0) {
      pinMode(_rst, OUTPUT);
      digitalWrite(_rst, HIGH);
      delay(20);
      digitalWrite(_rst, LOW);
      delay(50);
      digitalWrite(_rst, HIGH);
      delay(120);
    }

    writeCommand(0x11); // Sleep out
    delay(120);
    writeCommand(0x3A); // Pixel format: 16-bit RGB565
    writeData(0x05);
    writeCommand(0x36); // MADCTL
    writeData(0x00);
    writeCommand(0x21); // Display inversion ON (IPS)
    writeCommand(0x29); // Display ON
    delay(20);
  }

  void setRotation(uint8_t r) {
    Adafruit_GFX::setRotation(r);
    uint8_t madctl = 0x00;
    switch (rotation) {
      case 1: madctl = 0x60; break; // Landscape 420x116
      case 2: madctl = 0xC0; break;
      case 3: madctl = 0xA0; break;
      default: madctl = 0x00; break;
    }
    writeCommand(0x36);
    writeData(madctl);
  }

  void invertDisplay(bool i) {
    writeCommand(i ? 0x21 : 0x20);
  }

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (x < 0 || y < 0 || x >= width() || y >= height()) return;
    setAddrWindow(x, y, x, y);
    _spi->beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
    digitalWrite(_cs, LOW);
    digitalWrite(_dc, HIGH);
    _spi->write16(color);
    digitalWrite(_cs, HIGH);
    _spi->endTransaction();
  }

  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) override {
    if (w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > width()) w = width() - x;
    if (y + h > height()) h = height() - y;
    if (w <= 0 || h <= 0) return;

    setAddrWindow(x, y, x + w - 1, y + h - 1);
    _spi->beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
    digitalWrite(_cs, LOW);
    digitalWrite(_dc, HIGH);
    uint32_t count = (uint32_t)w * (uint32_t)h;
    while (count--) {
      _spi->write16(color);
    }
    digitalWrite(_cs, HIGH);
    _spi->endTransaction();
  }

  void fillScreen(uint16_t color) override {
    fillRect(0, 0, width(), height(), color);
  }

private:
  SPIClass *_spi;
  int8_t _cs, _dc, _rst;

  void writeCommand(uint8_t cmd) {
    _spi->beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
    digitalWrite(_cs, LOW);
    digitalWrite(_dc, LOW);
    _spi->write(cmd);
    digitalWrite(_cs, HIGH);
    _spi->endTransaction();
  }

  void writeData(uint8_t data) {
    _spi->beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
    digitalWrite(_cs, LOW);
    digitalWrite(_dc, HIGH);
    _spi->write(data);
    digitalWrite(_cs, HIGH);
    _spi->endTransaction();
  }

  void setAddrWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    writeCommand(0x2A);
    writeData(x0 >> 8); writeData(x0 & 0xFF);
    writeData(x1 >> 8); writeData(x1 & 0xFF);
    writeCommand(0x2B);
    writeData(y0 >> 8); writeData(y0 & 0xFF);
    writeData(y1 >> 8); writeData(y1 & 0xFF);
    writeCommand(0x2C);
  }
};

#endif // NV3006B_DISPLAY_H
