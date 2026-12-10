// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Keypad.h"

Keypad::Keypad(char *userKeymap, byte *row, byte *col, byte numRows, byte numCols)
    : holdTimer(0),
      startTime(0),
      keymap(userKeymap),
      rowPins(row),
      columnPins(col),
      debounceTime(10),
      holdTime(500),
      single_key(false),
      keypadEventListener(nullptr) {
  sizeKpd.rows = numRows > MAPSIZE ? MAPSIZE : numRows;
  sizeKpd.columns = numCols > 16 ? 16 : numCols;
  for (byte i = 0; i < MAPSIZE; i++) bitMap[i] = 0;
  for (byte i = 0; i < LIST_MAX; i++) {
    key[i].kchar = NO_KEY;
    key[i].kcode = -1;
    key[i].kstate = IDLE;
    key[i].stateChanged = false;
  }
}

void Keypad::begin(char *userKeymap) {
  keymap = userKeymap;
}

char Keypad::getKey() {
  single_key = true;
  if (getKeys() && key[0].stateChanged && key[0].kstate == PRESSED) {
    return key[0].kchar;
  }
  single_key = false;
  return NO_KEY;
}

bool Keypad::getKeys() {
  unsigned long now = millis();
  if ((now - startTime) < debounceTime) return false;
  scanKeys();
  bool anyActivity = updateList();
  startTime = now;
  return anyActivity;
}

void Keypad::scanKeys() {
  for (byte r = 0; r < sizeKpd.rows; r++) {
    pin_mode(rowPins[r], INPUT_PULLUP);
  }
  for (byte c = 0; c < sizeKpd.columns; c++) {
    pin_mode(columnPins[c], OUTPUT);
    pin_write(columnPins[c], LOW);
    for (byte r = 0; r < sizeKpd.rows; r++) {
      boolean closed = (pin_read(rowPins[r]) == LOW);
      if (closed) bitMap[r] |= (uint(1) << c);
      else bitMap[r] &= ~(uint(1) << c);
    }
    pin_write(columnPins[c], HIGH);
    pin_mode(columnPins[c], INPUT);
  }
}

bool Keypad::updateList() {
  bool anyActivity = false;

  // Clear finished IDLE slots
  for (byte i = 0; i < LIST_MAX; i++) {
    if (key[i].kstate == IDLE) {
      key[i].kchar = NO_KEY;
      key[i].kcode = -1;
      key[i].stateChanged = false;
    }
  }

  for (byte r = 0; r < sizeKpd.rows; r++) {
    for (byte c = 0; c < sizeKpd.columns; c++) {
      boolean buttonClosed = ((bitMap[r] >> c) & 1U) != 0;
      int code = r * sizeKpd.columns + c;
      char ch = keymap ? keymap[code] : NO_KEY;
      int idx = findInList(code);

      if (idx >= 0) {
        nextKeyState((byte)idx, buttonClosed);
      } else if (buttonClosed) {
        for (byte i = 0; i < LIST_MAX; i++) {
          if (key[i].kchar == NO_KEY) {
            key[i].kchar = ch;
            key[i].kcode = code;
            key[i].kstate = IDLE;
            nextKeyState(i, true);
            break;
          }
        }
      }
    }
  }

  for (byte i = 0; i < LIST_MAX; i++) {
    if (key[i].stateChanged) anyActivity = true;
  }
  return anyActivity;
}

void Keypad::nextKeyState(byte idx, boolean buttonClosed) {
  key[idx].stateChanged = false;
  switch (key[idx].kstate) {
    case IDLE:
      if (buttonClosed) {
        transitionTo(idx, PRESSED);
        holdTimer = millis();
      }
      break;
    case PRESSED:
      if (!buttonClosed) {
        transitionTo(idx, RELEASED);
      } else if ((millis() - holdTimer) > holdTime) {
        transitionTo(idx, HOLD);
      }
      break;
    case HOLD:
      if (!buttonClosed) {
        transitionTo(idx, RELEASED);
      }
      break;
    case RELEASED:
      transitionTo(idx, IDLE);
      break;
  }
}

void Keypad::transitionTo(byte idx, KeyState nextState) {
  key[idx].kstate = nextState;
  key[idx].stateChanged = true;
  if (single_key) {
    if (keypadEventListener && idx == 0) keypadEventListener(key[0].kchar);
  } else {
    if (keypadEventListener) keypadEventListener(key[idx].kchar);
  }
}

bool Keypad::isPressed(char keyChar) {
  for (byte i = 0; i < LIST_MAX; i++) {
    if (key[i].kchar == keyChar && (key[i].kstate == PRESSED || key[i].kstate == HOLD)) {
      return true;
    }
  }
  return false;
}

int Keypad::findInList(char keyChar) {
  for (byte i = 0; i < LIST_MAX; i++) {
    if (key[i].kchar == keyChar) return i;
  }
  return -1;
}

int Keypad::findInList(int keyCode) {
  for (byte i = 0; i < LIST_MAX; i++) {
    if (key[i].kcode == keyCode) return i;
  }
  return -1;
}

char Keypad::waitForKey() {
  char k = NO_KEY;
  while ((k = getKey()) == NO_KEY) {
    delay(1);
  }
  return k;
}

KeyState Keypad::getState() {
  return key[0].kstate;
}

bool Keypad::keyStateChanged() {
  return key[0].stateChanged;
}

byte Keypad::numKeys() {
  return sizeof(key) / sizeof(Key);
}

void Keypad::setDebounceTime(uint debounce) {
  debounceTime = debounce < 1 ? 1 : debounce;
}

void Keypad::setHoldTime(uint hold) {
  holdTime = hold;
}

void Keypad::addEventListener(void (*listener)(char)) {
  keypadEventListener = listener;
}
