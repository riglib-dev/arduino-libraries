// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "Adafruit_Sensor.h"

void Adafruit_Sensor::printSensorDetails() {
  sensor_t s;
  getSensor(&s);
  Serial.println(F("------------------------------------"));
  Serial.print(F("Sensor:       "));
  Serial.println(s.name);
  Serial.print(F("Driver Ver:   "));
  Serial.println(s.version);
  Serial.print(F("Unique ID:    "));
  Serial.println(s.sensor_id);
  Serial.print(F("Min Value:    "));
  Serial.println(s.min_value);
  Serial.print(F("Max Value:    "));
  Serial.println(s.max_value);
  Serial.print(F("Resolution:   "));
  Serial.println(s.resolution);
  Serial.println(F("------------------------------------"));
}
