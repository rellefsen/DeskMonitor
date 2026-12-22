#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Adafruit_SHT4x.h>
#include <time.h>

#include "config.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

#if PRESSURE_SENSOR_BMP390
#include <Adafruit_BMP3XX.h>
static Adafruit_BMP3XX pressureSensor;
#else
#include <Adafruit_BME280.h>
static Adafruit_BME280 pressureSensor;
#endif

static Adafruit_SHT4x sht4;
static WiFiClient wifiClient;
static PubSubClient mqtt(wifiClient);

static bool shtReady = false;
static bool pressureReady = false;
static bool ntpStarted = false;
static uint32_t lastSampleMs = 0;
static uint32_t lastWifiAttempt = 0;
static uint32_t lastMqttAttempt = 0;

static bool beginPressure() {
#if PRESSURE_SENSOR_BMP390
  if (pressureSensor.begin_I2C(PRESSURE_ADDR_PRIMARY, &Wire)) {
    pressureSensor.setTemperatureOversampling(BMP3_OVERSAMPLING_8X);
    pressureSensor.setPressureOversampling(BMP3_OVERSAMPLING_4X);
    pressureSensor.setIIRFilterCoeff(BMP3_IIR_FILTER_COEFF_3);
    pressureSensor.setOutputDataRate(BMP3_ODR_50_HZ);
    return true;
  }
  return pressureSensor.begin_I2C(PRESSURE_ADDR_SECONDARY, &Wire);
#else
  if (pressureSensor.begin(PRESSURE_ADDR_PRIMARY, &Wire)) {
    pressureSensor.setSampling(Adafruit_BME280::MODE_FORCED,
                               Adafruit_BME280::SAMPLING_X1,
                               Adafruit_BME280::SAMPLING_X4,
                               Adafruit_BME280::SAMPLING_NONE,
                               Adafruit_BME280::FILTER_OFF);
    return true;
  }
  return pressureSensor.begin(PRESSURE_ADDR_SECONDARY, &Wire);
#endif
}

static float readPressureHpa() {
  if (!pressureReady) {
    pressureReady = beginPressure();
    if (!pressureReady) {
      return NAN;
    }
  }
#if PRESSURE_SENSOR_BMP390
  if (!pressureSensor.performReading()) {
    pressureReady = false;
    return NAN;
  }
  return pressureSensor.pressure / 100.0f;
#else
  if (!pressureSensor.takeForcedMeasurement()) {
    pressureReady = false;
    return NAN;
  }
  // Humidity from the BME280 is ignored; SHT41 is the humidity source.
  return pressureSensor.readPressure() / 100.0f;
#endif
}

static bool readSht(float *tempC, float *rh) {
  if (!shtReady) {
    shtReady = sht4.begin(&Wire);
    if (!shtReady) {
      return false;
    }
    sht4.setPrecision(SHT4X_HIGH_PRECISION);
    sht4.setHeater(SHT4X_NO_HEATER);
  }
  sensors_event_t humidity;
  sensors_event_t temp;
  if (!sht4.getEvent(&humidity, &temp)) {
    shtReady = false;
    return false;
  }
  *tempC = temp.temperature;
  *rh = humidity.relative_humidity;
  return true;
}

static bool shouldHeat(float tempC, float rh) {
  if (rh >= HEATER_RH_THRESHOLD) {
    return true;
  }
  return tempC <= HEATER_COLD_TEMP_C && rh >= HEATER_COLD_RH_THRESHOLD;
}

static void ensureWifi() {
  if (WiFi.status() == WL_CONNECTED) {
    if (!ntpStarted) {
      configTime(0, 0, NTP_SERVER);
      ntpStarted = true;
    }
    return;
  }
  if (millis() - lastWifiAttempt < WIFI_RETRY_MS) {
    return;
  }
  lastWifiAttempt = millis();
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

static void ensureMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) {
    return;
  }
  if (millis() - lastMqttAttempt < MQTT_RETRY_MS) {
    return;
  }
  lastMqttAttempt = millis();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);
  mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD);
}

static uint32_t unixTimeOrZero() {
  time_t now = time(nullptr);
  return now > 1700000000 ? (uint32_t)now : 0;
}

static void publishSample() {
  float tempC = NAN;
  float rh = NAN;
  bool heaterUsed = false;

  if (readSht(&tempC, &rh)) {
    Serial.printf("SHT41 T=%.2f C RH=%.1f %%\n", tempC, rh);
    if (shouldHeat(tempC, rh)) {
      heaterUsed = true;
      Serial.println("Running SHT41 heater cycle");
      sht4.setHeater(SHT4X_HIGH_HEATER_1S);
      float heatT = NAN;
      float heatRh = NAN;
      readSht(&heatT, &heatRh);  // heater reading is not published
      sht4.setHeater(SHT4X_NO_HEATER);
      delay(HEATER_COOLDOWN_MS);
      readSht(&tempC, &rh);
    }
  } else {
    Serial.println("SHT41 read failed");
  }

  const float pressureHpa = readPressureHpa();
  Serial.printf("P=%.1f hPa heater=%s\n", pressureHpa,
                heaterUsed ? "true" : "false");

  if (!mqtt.connected()) {
    Serial.println("MQTT not connected; sample not published");
    return;
  }

  JsonDocument doc;
  doc["ts"] = unixTimeOrZero();
  doc["temp_c"] = isnan(tempC) ? 0.0 : roundf(tempC * 10.0f) / 10.0f;
  doc["rh_pct"] = isnan(rh) ? 0.0 : roundf(rh * 10.0f) / 10.0f;
  doc["pressure_hpa"] =
      isnan(pressureHpa) ? 0.0 : roundf(pressureHpa * 10.0f) / 10.0f;
  doc["heater"] = heaterUsed;

  char payload[192];
  serializeJson(doc, payload, sizeof(payload));
  const bool published =
      mqtt.publish(MQTT_TOPIC_WEATHER, payload, true /* retained */);
  Serial.printf("MQTT %s: %s\n", published ? "published" : "publish failed",
                payload);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("DeskMonitor weather node start");

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(I2C_CLOCK_HZ);

  shtReady = sht4.begin(&Wire);
  if (!shtReady) {
    Serial.println("SHT41 not found at 0x44");
  } else {
    sht4.setPrecision(SHT4X_HIGH_PRECISION);
    sht4.setHeater(SHT4X_NO_HEATER);
  }

  pressureReady = beginPressure();
  if (!pressureReady) {
#if PRESSURE_SENSOR_BMP390
    Serial.println("BMP390 not found");
#else
    Serial.println("BME280 not found");
#endif
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiAttempt = millis();
  lastSampleMs = millis() - SAMPLE_INTERVAL_MS;
}

void loop() {
  ensureWifi();
  ensureMqtt();
  if (mqtt.connected()) {
    mqtt.loop();
  }

  if (millis() - lastSampleMs >= SAMPLE_INTERVAL_MS) {
    lastSampleMs = millis();
    publishSample();
  }
}
