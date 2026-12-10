// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#pragma once

#include <Adafruit_Sensor.h>
#include "DHT.h"

class DHT_Unified {
public:
  DHT_Unified(uint8_t pin, uint8_t type, uint8_t count = 6, int32_t tempSensorId = -1,
              int32_t humiditySensorId = -1);

  void begin();

  class Temperature : public Adafruit_Sensor {
  public:
    Temperature(DHT_Unified *parent, int32_t id);
    bool getEvent(sensors_event_t *event) override;
    void getSensor(sensor_t *sensor) override;

  private:
    DHT_Unified *_parent;
    int32_t _id;
  };

  class Humidity : public Adafruit_Sensor {
  public:
    Humidity(DHT_Unified *parent, int32_t id);
    bool getEvent(sensors_event_t *event) override;
    void getSensor(sensor_t *sensor) override;

  private:
    DHT_Unified *_parent;
    int32_t _id;
  };

  Temperature temperature() { return _temp; }
  Humidity humidity() { return _humidity; }

private:
  void setName(sensor_t *sensor) const;
  void setMinDelay(sensor_t *sensor) const;

  DHT _dht;
  uint8_t _type;
  Temperature _temp;
  Humidity _humidity;
};
