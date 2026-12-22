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

struct BatteryPoint {
  float volts;
  int pct;
};

#if BATTERY_CHEMISTRY == BATTERY_LIFEPO4
// Resting LiFePO4 curve. Flat mid-band around 3.2–3.3 V.
// Compile-time option only: LiFePO4 needs a charger other than the stock CN3165.
static const BatteryPoint kBatteryCurve[] = {
    {3.40f, 100}, {3.35f, 90}, {3.32f, 80}, {3.30f, 70}, {3.28f, 60},
    {3.26f, 50},  {3.24f, 40}, {3.22f, 30}, {3.20f, 20}, {3.10f, 10},
    {3.00f, 5},   {2.80f, 0},
};
#else
// Default: resting 3.7 V LiPo / Li-ion curve for the stock CN3165 4.2 V charger.
static const BatteryPoint kBatteryCurve[] = {
    {4.20f, 100}, {4.06f, 90}, {3.98f, 80}, {3.92f, 70}, {3.87f, 60},
    {3.82f, 50},  {3.79f, 40}, {3.75f, 30}, {3.70f, 20}, {3.60f, 10},
    {3.40f, 5},   {3.20f, 0},
};
#endif

static int batteryPercent(float volts) {
  const size_t n = sizeof(kBatteryCurve) / sizeof(kBatteryCurve[0]);
  if (volts >= kBatteryCurve[0].volts) {
    return 100;
  }
  if (volts <= kBatteryCurve[n - 1].volts) {
    return 0;
  }
  for (size_t i = 0; i < n - 1; ++i) {
    const BatteryPoint &hi = kBatteryCurve[i];
    const BatteryPoint &lo = kBatteryCurve[i + 1];
    if (volts <= hi.volts && volts >= lo.volts) {
      const float span = hi.volts - lo.volts;
      const float t = span > 0 ? (volts - lo.volts) / span : 0;
      return (int)lroundf(lo.pct + t * (hi.pct - lo.pct));
    }
  }
  return 0;
}

static float readBatteryVolts() {
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_BATTERY_ADC, ADC_11db);
  uint32_t sumMv = 0;
  const int samples = 16;
  for (int i = 0; i < samples; ++i) {
    sumMv += analogReadMilliVolts(PIN_BATTERY_ADC);
    delay(2);
  }
  return (sumMv / (float)samples) * BATTERY_DIVIDER / 1000.0f;
}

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
#if PRESSURE_SENSOR_BMP390
  if (!pressureSensor.performReading()) {
    return NAN;
  }
  return pressureSensor.pressure / 100.0f;
#else
  if (!pressureSensor.takeForcedMeasurement()) {
    return NAN;
  }
  // Humidity from the BME280 is ignored; SHT41 is the humidity source.
  return pressureSensor.readPressure() / 100.0f;
#endif
}

static bool readSht(float *tempC, float *rh) {
  sensors_event_t humidity;
  sensors_event_t temp;
  if (!sht4.getEvent(&humidity, &temp)) {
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

static bool connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_TIMEOUT_MS) {
    delay(200);
  }
  return WiFi.status() == WL_CONNECTED;
}

static bool connectMqtt() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);
  const uint32_t start = millis();
  while (!mqtt.connected() && millis() - start < MQTT_TIMEOUT_MS) {
    if (mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD)) {
      return true;
    }
    delay(400);
  }
  return mqtt.connected();
}

static uint32_t unixTimeOrZero() {
  configTime(0, 0, NTP_SERVER);
  const uint32_t start = millis();
  while (millis() - start < 5000) {
    time_t now = time(nullptr);
    if (now > 1700000000) {
      return (uint32_t)now;
    }
    delay(200);
  }
  return 0;
}

static void goToSleep() {
  mqtt.disconnect();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  Serial.printf("Deep sleep for %lu s\n", (unsigned long)SLEEP_SECONDS);
  Serial.flush();
  esp_sleep_enable_timer_wakeup((uint64_t)SLEEP_SECONDS * 1000000ULL);
  esp_deep_sleep_start();
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("DeskMonitor weather node wake");

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);

  if (!sht4.begin(&Wire)) {
    Serial.println("SHT41 not found at 0x44");
  }
  sht4.setPrecision(SHT4X_HIGH_PRECISION);
  sht4.setHeater(SHT4X_NO_HEATER);

  if (!beginPressure()) {
#if PRESSURE_SENSOR_BMP390
    Serial.println("BMP390 not found");
#else
    Serial.println("BME280 not found");
#endif
  }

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
  }

  const float pressureHpa = readPressureHpa();
  const float batteryV = readBatteryVolts();
  const int batteryPct = batteryPercent(batteryV);
  Serial.printf("P=%.1f hPa  bat=%.3f V (%d%%) heater=%s\n", pressureHpa,
                batteryV, batteryPct, heaterUsed ? "true" : "false");

  if (!connectWifi()) {
    Serial.println("Wi-Fi failed");
    goToSleep();
  }

  const uint32_t ts = unixTimeOrZero();
  if (!connectMqtt()) {
    Serial.println("MQTT failed");
    goToSleep();
  }

  JsonDocument doc;
  doc["ts"] = ts;
  doc["temp_c"] = isnan(tempC) ? 0.0 : roundf(tempC * 10.0f) / 10.0f;
  doc["rh_pct"] = isnan(rh) ? 0.0 : roundf(rh * 10.0f) / 10.0f;
  doc["pressure_hpa"] =
      isnan(pressureHpa) ? 0.0 : roundf(pressureHpa * 10.0f) / 10.0f;
  doc["battery_v"] = roundf(batteryV * 1000.0f) / 1000.0f;
  doc["battery_pct"] = batteryPct;
  doc["heater"] = heaterUsed;

  char payload[256];
  serializeJson(doc, payload, sizeof(payload));
  const bool published =
      mqtt.publish(MQTT_TOPIC_WEATHER, payload, true /* retained */);
  Serial.printf("MQTT %s: %s\n", published ? "published" : "publish failed",
                payload);
  mqtt.loop();
  delay(200);
  goToSleep();
}

void loop() {}
