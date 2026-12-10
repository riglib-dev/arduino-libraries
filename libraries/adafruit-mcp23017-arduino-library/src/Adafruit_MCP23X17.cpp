// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_MCP23X17.h"

Adafruit_MCP23X17::Adafruit_MCP23X17() {
  pinCount = 16;
}

uint8_t Adafruit_MCP23X17::readGPIOA() {
  return readReg(MCP23XXX_GPIO, 0);
}

void Adafruit_MCP23X17::writeGPIOA(uint8_t value) {
  writeReg(MCP23XXX_GPIO, 0, value);
}

uint8_t Adafruit_MCP23X17::readGPIOB() {
  return readReg(MCP23XXX_GPIO, 1);
}

void Adafruit_MCP23X17::writeGPIOB(uint8_t value) {
  writeReg(MCP23XXX_GPIO, 1, value);
}

uint16_t Adafruit_MCP23X17::readGPIOAB() {
  uint8_t a = readGPIOA();
  uint8_t b = readGPIOB();
  return (uint16_t)(((uint16_t)b << 8) | a);
}

void Adafruit_MCP23X17::writeGPIOAB(uint16_t value) {
  writeGPIOA((uint8_t)(value & 0xFFU));
  writeGPIOB((uint8_t)(value >> 8));
}

uint8_t Adafruit_MCP23X17::readGPIO(uint8_t port) {
  return readReg(MCP23XXX_GPIO, port ? 1 : 0);
}

void Adafruit_MCP23X17::writeGPIO(uint8_t value, uint8_t port) {
  writeReg(MCP23XXX_GPIO, port ? 1 : 0, value);
}
