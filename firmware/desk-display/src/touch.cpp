#include "touch.h"

#include <Wire.h>

#include "config.h"

static bool i2cWrite(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

static bool i2cRead(uint8_t reg, uint8_t *buf, size_t len) {
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  const size_t got = Wire.requestFrom((int)TOUCH_ADDR, (int)len);
  if (got != len) {
    return false;
  }
  for (size_t i = 0; i < len; ++i) {
    buf[i] = Wire.read();
  }
  return true;
}

bool touchBegin() {
  pinMode(PIN_TOUCH_INT, OUTPUT);
  digitalWrite(PIN_TOUCH_INT, HIGH);
  delay(1);
  digitalWrite(PIN_TOUCH_INT, LOW);
  delay(1);

  pinMode(PIN_TOUCH_RST, OUTPUT);
  digitalWrite(PIN_TOUCH_RST, LOW);
  delay(10);
  digitalWrite(PIN_TOUCH_RST, HIGH);
  delay(300);

  pinMode(PIN_TOUCH_INT, INPUT_PULLUP);

  Wire.begin(PIN_TOUCH_SDA, PIN_TOUCH_SCL);
  Wire.setClock(400000);

  // Disable automatic low-power mode so swipes stay responsive.
  i2cWrite(0xFE, 0xFF);

  uint8_t chipId = 0;
  if (!i2cRead(0xA7, &chipId, 1)) {
    Serial.println("CST816D not responding");
    return false;
  }
  Serial.printf("CST816 chip id=0x%02X\n", chipId);
  return true;
}

bool touchRead(TouchSample *out) {
  uint8_t data[6] = {0};
  if (!i2cRead(0x01, data, 6)) {
    out->pressed = false;
    return false;
  }
  out->gesture = data[0];
  const uint8_t fingers = data[1];
  out->x = ((data[2] & 0x0F) << 8) | data[3];
  out->y = ((data[4] & 0x0F) << 8) | data[5];
  if (out->x > 239) {
    out->x = 239;
  }
  if (out->y > 239) {
    out->y = 239;
  }
  out->pressed = fingers > 0;
  return true;
}
