#pragma once

// GC9A01 SPI
static const int PIN_LCD_SCLK = 6;
static const int PIN_LCD_MOSI = 7;
static const int PIN_LCD_MISO = 8;  // unused by panel; set to avoid C3 SPI attach issues
static const int PIN_LCD_DC = 2;
static const int PIN_LCD_CS = 10;
static const int PIN_LCD_RST = -1;  // tied to EN
static const int PIN_LCD_BL = 3;

// CST816D I2C
static const int PIN_TOUCH_SDA = 4;
static const int PIN_TOUCH_SCL = 5;
static const int PIN_TOUCH_INT = 0;
static const int PIN_TOUCH_RST = 1;
static const uint8_t TOUCH_ADDR = 0x15;

static const int PIN_BOOT = 9;

static const uint16_t SCREEN_W = 240;
static const uint16_t SCREEN_H = 240;

#define MQTT_CLIENT_ID "deskmonitor-display"
#define MQTT_TOPIC_K8S "k8s/summary"
#define MQTT_TOPIC_WEATHER "weather/outdoor"
#define MQTT_TOPIC_MESH "msh/#"

static const uint32_t WIFI_RETRY_MS = 5000;
static const uint32_t MQTT_RETRY_MS = 3000;
static const uint32_t STALE_MS_K8S = 60000;
static const uint32_t STALE_MS_WEATHER = 20UL * 60UL * 1000UL;
static const uint32_t MESH_NODE_TTL_MS = 15UL * 60UL * 1000UL;
static const int MESH_NODE_MAX = 32;
