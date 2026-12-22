#pragma once

// I2C on FireBeetle 2 ESP32-C6: SDA=GPIO19, SCL=GPIO20
static const int PIN_I2C_SDA = 19;
static const int PIN_I2C_SCL = 20;

// Onboard battery divider is on GPIO0 (ADC). Reading is half of battery voltage.
static const int PIN_BATTERY_ADC = 0;
static const float BATTERY_DIVIDER = 2.0f;

static const uint8_t SHT41_ADDR = 0x44;
static const uint8_t PRESSURE_ADDR_PRIMARY = 0x76;
static const uint8_t PRESSURE_ADDR_SECONDARY = 0x77;

// Heater: run when humidity is high (condensation / snow / fog).
static const float HEATER_RH_THRESHOLD = 90.0f;
static const float HEATER_COLD_RH_THRESHOLD = 80.0f;
static const float HEATER_COLD_TEMP_C = 5.0f;
static const uint32_t HEATER_COOLDOWN_MS = 2500;

// Deep sleep between samples. Brief asks for 5–10 minutes.
static const uint32_t SLEEP_SECONDS = 8 * 60;

static const uint32_t WIFI_TIMEOUT_MS = 20000;
static const uint32_t MQTT_TIMEOUT_MS = 10000;
static const char *MQTT_TOPIC_WEATHER = "weather/outdoor";
static const char *MQTT_CLIENT_ID = "deskmonitor-weather";
static const char *NTP_SERVER = "pool.ntp.org";

// Pressure sensor: 0 = BME280 (default), 1 = BMP390
#ifndef PRESSURE_SENSOR_BMP390
#define PRESSURE_SENSOR_BMP390 0
#endif

#define BATTERY_LIPO 1
#define BATTERY_LIFEPO4 2
// Default matches the FireBeetle stock CN3165 4.2 V charger and a 3.7 V LiPo.
// LiFePO4 needs a different charge path; select it only with a suitable charger:
//   -DBATTERY_CHEMISTRY=BATTERY_LIFEPO4
#ifndef BATTERY_CHEMISTRY
#define BATTERY_CHEMISTRY BATTERY_LIPO
#endif
