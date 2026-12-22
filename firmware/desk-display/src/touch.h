#pragma once

#include <Arduino.h>

struct TouchSample {
  bool pressed;
  uint16_t x;
  uint16_t y;
  uint8_t gesture;
};

bool touchBegin();
bool touchRead(TouchSample *out);
