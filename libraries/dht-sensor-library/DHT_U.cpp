// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
#include "DHT_U.h"
#include <string.h>

DHT_Unified::DHT_Unified(uint8_t pin, uint8_t type, uint8_t count, int32_t tempSensorId,
                         int32_t humiditySensorId)
    : _dht(pin, type, count),
      _type(type),
      _temp(this, tempSensorId),
      _humidity(this, humiditySensorId) {}

void DHT_Unified::begin() {
  _dht.begin();
}

void DHT_Unified::setName(sensor_t *sensor) const {
  const char *label = "DHT";
  if (_type == DHT11) label = "DHT11";
  else if (_type == DHT12) label = "DHT12";
  else if (_type == DHT21) label = "DHT21";
  else if (_type == DHT22) label = "DHT22";
  strncpy(sensor->name, label, sizeof(sensor->name) - 1);
  sensor->name[sizeof(sensor->name) - 1] = '\0';
}

void DHT_Unified::setMinDelay(sensor_t *sensor) const {
  sensor->min_delay = (_type == DHT11) ? 1000000L : 2000000L;
}

DHT_Unified::Temperature::Temperature(DHT_Unified *parent, int32_t id)
    : _parent(parent), _id(id) {}

bool DHT_Unified::Temperature::getEvent(sensors_event_t *event) {
  memset(event, 0, sizeof(sensors_event_t));
  event->version = sizeof(sensors_event_t);
  event->sensor_id = _id;
  event->type = SENSOR_TYPE_AMBIENT_TEMPERATURE;
  event->timestamp = (int32_t)millis();
  event->temperature = _parent->_dht.readTemperature();
  return true;
}

void DHT_Unified::Temperature::getSensor(sensor_t *sensor) {
  memset(sensor, 0, sizeof(sensor_t));
  _parent->setName(sensor);
  sensor->version = 1;
  sensor->sensor_id = _id;
  sensor->type = SENSOR_TYPE_AMBIENT_TEMPERATURE;
  _parent->setMinDelay(sensor);
  if (_parent->_type == DHT11) {
    sensor->max_value = 50.0f;
    sensor->min_value = 0.0f;
    sensor->resolution = 2.0f;
  } else {
    sensor->max_value = 80.0f;
    sensor->min_value = -40.0f;
    sensor->resolution = 0.1f;
  }
}

DHT_Unified::Humidity::Humidity(DHT_Unified *parent, int32_t id)
    : _parent(parent), _id(id) {}

bool DHT_Unified::Humidity::getEvent(sensors_event_t *event) {
  memset(event, 0, sizeof(sensors_event_t));
  event->version = sizeof(sensors_event_t);
  event->sensor_id = _id;
  event->type = SENSOR_TYPE_RELATIVE_HUMIDITY;
  event->timestamp = (int32_t)millis();
  event->relative_humidity = _parent->_dht.readHumidity();
  return true;
}

void DHT_Unified::Humidity::getSensor(sensor_t *sensor) {
  memset(sensor, 0, sizeof(sensor_t));
  _parent->setName(sensor);
  sensor->version = 1;
  sensor->sensor_id = _id;
  sensor->type = SENSOR_TYPE_RELATIVE_HUMIDITY;
  _parent->setMinDelay(sensor);
  if (_parent->_type == DHT11) {
    sensor->max_value = 80.0f;
    sensor->min_value = 20.0f;
    sensor->resolution = 5.0f;
  } else {
    sensor->max_value = 100.0f;
    sensor->min_value = 0.0f;
    sensor->resolution = 0.1f;
  }
}
