// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once
#include <Arduino.h>

// HD44780 function-set font bit; public Arduino sketch interface.
#define LCD_5x8DOTS 0x00
#define LCD_5x10DOTS 0x04

class LiquidCrystal_I2C : public Print {
public:
  LiquidCrystal_I2C(uint8_t address, uint8_t columns, uint8_t rows);
  void init();
  void begin(uint8_t columns, uint8_t rows, uint8_t font = LCD_5x8DOTS);
  void clear();
  void home();
  void setCursor(uint8_t column, uint8_t row);
  void display();
  void noDisplay();
  void cursor();
  void noCursor();
  void blink();
  void noBlink();
  void backlight();
  void noBacklight();
  void setBacklight(uint8_t enabled);
  void scrollDisplayLeft();
  void scrollDisplayRight();
  void leftToRight();
  void rightToLeft();
  void autoscroll();
  void noAutoscroll();
  void createChar(uint8_t slot, uint8_t pixels[]);
  void command(uint8_t value);
  size_t write(uint8_t value) override;
  using Print::write;
private:
  uint8_t address_, columns_, rows_;
  uint8_t light_ = 0, display_ = 4, entry_ = 2;
  void port(uint8_t value);
  void nibble(uint8_t value);
  void send(uint8_t value, uint8_t rs);
};
