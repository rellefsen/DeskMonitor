#pragma once

// I2C on FireBeetle 2 ESP32-C6: SDA=GPIO19, SCL=GPIO20.
// SHT41 and the pressure sensor sit in the outdoor Stevenson screen on this bus.
static const int PIN_I2C_SDA = 19;
static const int PIN_I2C_SCL = 20;
static const uint32_t I2C_CLOCK_HZ = 100000;

static const uint8_t SHT41_ADDR = 0x44;
static const uint8_t PRESSURE_ADDR_PRIMARY = 0x76;
static const uint8_t PRESSURE_ADDR_SECONDARY = 0x77;

// Heater: run when humidity is high (condensation / snow / fog).
static const float HEATER_RH_THRESHOLD = 90.0f;
static const float HEATER_COLD_RH_THRESHOLD = 80.0f;
static const float HEATER_COLD_TEMP_C = 5.0f;
static const uint32_t HEATER_COOLDOWN_MS = 2500;
// 1 s heater every 30 s sample is about 3% duty, under the SHT41 10% limit.
static const uint32_t SAMPLE_INTERVAL_MS = 30000;

static const uint32_t WIFI_RETRY_MS = 5000;
static const uint32_t MQTT_RETRY_MS = 3000;
static const char *MQTT_TOPIC_WEATHER = "weather/outdoor";
static const char *MQTT_CLIENT_ID = "deskmonitor-weather";
static const char *NTP_SERVER = "pool.ntp.org";

// Pressure sensor: 0 = BME280 (default), 1 = BMP390
#ifndef PRESSURE_SENSOR_BMP390
#define PRESSURE_SENSOR_BMP390 0
#endif
