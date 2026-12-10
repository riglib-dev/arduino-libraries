// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Independent implementation from HD44780U table 6 / figure 24 and PCF8574.
// Backpack mapping: P0=RS, P1=RW, P2=E, P3=backlight, P4..7=D4..7.
#include "LiquidCrystal_I2C.h"
#include <Wire.h>

LiquidCrystal_I2C::LiquidCrystal_I2C(uint8_t address, uint8_t columns, uint8_t rows)
  : address_(address), columns_(columns), rows_(rows) {}
void LiquidCrystal_I2C::port(uint8_t value) {
  Wire.beginTransmission(address_);
  Wire.write(uint8_t(value | light_));
  Wire.endTransmission();
}
void LiquidCrystal_I2C::nibble(uint8_t value) {
  port(value);
  port(value | 4);
  delayMicroseconds(1);
  port(value);
  delayMicroseconds(1);
}
void LiquidCrystal_I2C::send(uint8_t value, uint8_t rs) {
  nibble((value & 0xf0) | rs);
  nibble((value << 4) | rs);
  delayMicroseconds(60);
}
void LiquidCrystal_I2C::command(uint8_t value) { send(value, 0); }
size_t LiquidCrystal_I2C::write(uint8_t value) { send(value, 1); return 1; }
void LiquidCrystal_I2C::init() { begin(columns_, rows_); }
void LiquidCrystal_I2C::begin(uint8_t columns, uint8_t rows, uint8_t font) {
  columns_ = columns;
  rows_ = rows ? (rows > 4 ? 4 : rows) : 1;
  Wire.begin();
  delay(50);
  port(0);
  nibble(0x30); delay(5);
  nibble(0x30); delayMicroseconds(150);
  nibble(0x30); delayMicroseconds(150);
  nibble(0x20); delayMicroseconds(60);
  command(0x20 | (rows_ > 1 ? 8 : (font & 4)));
  display_ = 0; command(8);
  clear();
  entry_ = 2; command(4 | entry_);
  display();
}
void LiquidCrystal_I2C::clear() { command(1); delay(2); }
void LiquidCrystal_I2C::home() { command(2); delay(2); }
void LiquidCrystal_I2C::setCursor(uint8_t column, uint8_t row) {
  if (row >= rows_) row = rows_ - 1;
  const uint8_t offset = (row & 1 ? 0x40 : 0) + (row >= 2 ? columns_ : 0);
  command(0x80 | (offset + column));
}
void LiquidCrystal_I2C::display() { display_ |= 4; command(8 | display_); }
void LiquidCrystal_I2C::noDisplay() { display_ &= ~4; command(8 | display_); }
void LiquidCrystal_I2C::cursor() { display_ |= 2; command(8 | display_); }
void LiquidCrystal_I2C::noCursor() { display_ &= ~2; command(8 | display_); }
void LiquidCrystal_I2C::blink() { display_ |= 1; command(8 | display_); }
void LiquidCrystal_I2C::noBlink() { display_ &= ~1; command(8 | display_); }
void LiquidCrystal_I2C::backlight() { light_ = 8; port(0); }
void LiquidCrystal_I2C::noBacklight() { light_ = 0; port(0); }
void LiquidCrystal_I2C::setBacklight(uint8_t enabled) { if (enabled) backlight(); else noBacklight(); }
void LiquidCrystal_I2C::scrollDisplayLeft() { command(0x18); }
void LiquidCrystal_I2C::scrollDisplayRight() { command(0x1c); }
void LiquidCrystal_I2C::leftToRight() { entry_ |= 2; command(4 | entry_); }
void LiquidCrystal_I2C::rightToLeft() { entry_ &= ~2; command(4 | entry_); }
void LiquidCrystal_I2C::autoscroll() { entry_ |= 1; command(4 | entry_); }
void LiquidCrystal_I2C::noAutoscroll() { entry_ &= ~1; command(4 | entry_); }
void LiquidCrystal_I2C::createChar(uint8_t slot, uint8_t pixels[]) {
  command(0x40 | ((slot & 7) << 3));
  for (uint8_t i = 0; i < 8; ++i) write(pixels[i]);
}
