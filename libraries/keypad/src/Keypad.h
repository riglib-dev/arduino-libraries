// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Arduino.h>
#include "Key.h"

#define LIST_MAX 10
#define MAPSIZE 10
#define makeKeymap(x) ((char *)(x))

typedef char KeypadEvent;

typedef struct {
  byte rows;
  byte columns;
} KeypadSize;

class Keypad : public Key {
public:
  Keypad(char *userKeymap, byte *row, byte *col, byte numRows, byte numCols);

  virtual void pin_mode(byte pinNum, byte mode) { pinMode(pinNum, mode); }
  virtual void pin_write(byte pinNum, boolean level) { digitalWrite(pinNum, level); }
  virtual int pin_read(byte pinNum) { return digitalRead(pinNum); }

  uint bitMap[MAPSIZE];
  Key key[LIST_MAX];
  unsigned long holdTimer;

  char getKey();
  bool getKeys();
  KeyState getState();
  void begin(char *userKeymap);
  bool isPressed(char keyChar);
  void setDebounceTime(uint);
  void setHoldTime(uint);
  void addEventListener(void (*listener)(char));
  int findInList(char keyChar);
  int findInList(int keyCode);
  char waitForKey();
  bool keyStateChanged();
  byte numKeys();

private:
  unsigned long startTime;
  char *keymap;
  byte *rowPins;
  byte *columnPins;
  KeypadSize sizeKpd;
  uint debounceTime;
  uint holdTime;
  bool single_key;
  void (*keypadEventListener)(char);

  void scanKeys();
  bool updateList();
  void nextKeyState(byte idx, boolean buttonClosed);
  void transitionTo(byte idx, KeyState nextState);
};
