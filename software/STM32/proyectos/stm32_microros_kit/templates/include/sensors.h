#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <VL53L0X.h>
namespace sensors {
  bool begin();
  bool measure(uint8_t sensor_index, float &meters);
}
