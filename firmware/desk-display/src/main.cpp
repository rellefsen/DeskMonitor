#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <lvgl.h>
#include <math.h>
#include <string.h>
#include <time.h>

#include "config.h"
#include "lgfx_config.hpp"
#include "touch.h"
#include "ui.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

static LGFX tft;
static WiFiClient wifiClient;
static PubSubClient mqtt(wifiClient);

static const uint32_t DRAW_BUF_LINES = 20;
static lv_disp_draw_buf_t drawBuf;
static lv_color_t buf1[SCREEN_W * DRAW_BUF_LINES];
static lv_disp_drv_t dispDrv;
static lv_indev_drv_t indevDrv;

static K8sSummary k8s = {};
static WeatherOutdoor weather = {};
static MeshState mesh = {};

struct MeshNode {
  uint32_t id;
  uint32_t last_ms;
};
static MeshNode meshNodes[MESH_NODE_MAX];

static uint32_t lastWifiAttempt = 0;
static uint32_t lastMqttAttempt = 0;
static uint32_t lastUiRefresh = 0;
static uint8_t lastGesture = 0;

static void dispFlush(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p) {
  const uint32_t w = area->x2 - area->x1 + 1;
  const uint32_t h = area->y2 - area->y1 + 1;
  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, w, h);
  tft.writePixels((lgfx::rgb565_t *)&color_p->full, w * h);
  tft.endWrite();
  lv_disp_flush_ready(drv);
}

static void touchpadRead(lv_indev_drv_t *, lv_indev_data_t *data) {
  TouchSample sample;
  if (!touchRead(&sample)) {
    data->state = LV_INDEV_STATE_REL;
    return;
  }
  data->point.x = sample.x;
  data->point.y = sample.y;
  data->state = sample.pressed ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;

  if (sample.gesture != 0 && sample.gesture != lastGesture) {
    if (sample.gesture == 0x03) {  // slide left
      uiNextPage();
    } else if (sample.gesture == 0x04) {  // slide right
      uiPrevPage();
    }
  }
  lastGesture = sample.pressed ? sample.gesture : 0;
}

static void rememberMeshNode(uint32_t id) {
  if (id == 0) {
    return;
  }
  const uint32_t now = millis();
  int freeSlot = -1;
  int oldest = 0;
  for (int i = 0; i < MESH_NODE_MAX; ++i) {
    if (meshNodes[i].id == id) {
      meshNodes[i].last_ms = now;
      return;
    }
    if (meshNodes[i].id == 0 && freeSlot < 0) {
      freeSlot = i;
    }
    if (meshNodes[i].last_ms < meshNodes[oldest].last_ms) {
      oldest = i;
    }
  }
  const int slot = freeSlot >= 0 ? freeSlot : oldest;
  meshNodes[slot].id = id;
  meshNodes[slot].last_ms = now;
}

static int countMeshNodes() {
  const uint32_t now = millis();
  int n = 0;
  for (int i = 0; i < MESH_NODE_MAX; ++i) {
    if (meshNodes[i].id != 0 && now - meshNodes[i].last_ms <= MESH_NODE_TTL_MS) {
      n++;
    }
  }
  return n;
}

static void copyTrunc(char *dst, size_t dstLen, const char *src) {
  if (!src) {
    dst[0] = 0;
    return;
  }
  strncpy(dst, src, dstLen - 1);
  dst[dstLen - 1] = 0;
}

static void handleK8s(const char *payload, unsigned int len) {
  JsonDocument doc;
  if (deserializeJson(doc, payload, len)) {
    return;
  }
  k8s.valid = true;
  k8s.received_ms = millis();
  k8s.ts = doc["ts"] | 0;
  k8s.cpu_pct = doc["cpu_pct"] | 0.0f;
  k8s.ram_pct = doc["ram_pct"] | 0.0f;
  k8s.pods_running = doc["pods_running"] | 0;
  k8s.pods_pending = doc["pods_pending"] | 0;
  k8s.pods_failed = doc["pods_failed"] | 0;
  k8s.nodes_ready = doc["nodes_ready"] | 0;
  k8s.nodes_total = doc["nodes_total"] | 0;
  k8s.alert_count = 0;
  k8s.alert_severity[0] = 0;
  k8s.alert_name[0] = 0;
  k8s.alert_node[0] = 0;
  JsonArray alerts = doc["alerts"].as<JsonArray>();
  if (!alerts.isNull()) {
    k8s.alert_count = alerts.size();
    if (k8s.alert_count > 0) {
      JsonObject first = alerts[0];
      copyTrunc(k8s.alert_severity, sizeof(k8s.alert_severity),
                first["severity"] | "warning");
      copyTrunc(k8s.alert_name, sizeof(k8s.alert_name), first["name"] | "");
      copyTrunc(k8s.alert_node, sizeof(k8s.alert_node), first["node"] | "");
    }
  }
  uiApplyK8s(k8s);
}

static void handleWeather(const char *payload, unsigned int len) {
  JsonDocument doc;
  if (deserializeJson(doc, payload, len)) {
    return;
  }
  weather.valid = true;
  weather.received_ms = millis();
  weather.ts = doc["ts"] | 0;
  weather.temp_c = doc["temp_c"] | 0.0f;
  weather.rh_pct = doc["rh_pct"] | 0.0f;
  weather.pressure_hpa = doc["pressure_hpa"] | 0.0f;
  weather.battery_v = doc["battery_v"] | 0.0f;
  weather.battery_pct = doc["battery_pct"] | 0;
  weather.heater = doc["heater"] | false;
  uiApplyWeather(weather);
}

static void handleMesh(const char *topic, const char *payload, unsigned int len) {
  // Ignore protobuf uplink topics; the display consumes JSON only.
  if (strstr(topic, "/json/") == nullptr) {
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, payload, len)) {
    return;
  }
  mesh.valid = true;
  mesh.received_ms = millis();
  const uint32_t from = doc["from"] | 0;
  rememberMeshNode(from);
  mesh.node_count = countMeshNodes();

  if (doc["snr"].is<float>() || doc["snr"].is<int>()) {
    mesh.last_snr = doc["snr"].as<float>();
    mesh.have_signal = true;
  }
  if (doc["rssi"].is<int>()) {
    mesh.last_rssi = doc["rssi"].as<int>();
    mesh.have_signal = true;
  }

  const char *type = doc["type"] | "";
  if (strcmp(type, "text") == 0) {
    const char *text = nullptr;
    if (doc["payload"].is<const char *>()) {
      text = doc["payload"];
    } else {
      text = doc["payload"]["text"] | "";
    }
    copyTrunc(mesh.last_text, sizeof(mesh.last_text), text);
    const char *sender = doc["sender"] | "";
    if (sender[0]) {
      copyTrunc(mesh.last_from, sizeof(mesh.last_from), sender);
    } else {
      snprintf(mesh.last_from, sizeof(mesh.last_from), "!%08lx",
               (unsigned long)from);
    }
  } else if (strcmp(type, "nodeinfo") == 0) {
    const char *shortName = doc["payload"]["shortname"] | "";
    if (shortName[0] && mesh.last_from[0] == 0) {
      copyTrunc(mesh.last_from, sizeof(mesh.last_from), shortName);
    }
  }
  uiApplyMesh(mesh);
}

static void onMqtt(char *topic, byte *payload, unsigned int length) {
  // Copy because PubSubClient payload is not NUL-terminated.
  static char buf[1536];
  if (length >= sizeof(buf)) {
    length = sizeof(buf) - 1;
  }
  memcpy(buf, payload, length);
  buf[length] = 0;

  if (strcmp(topic, MQTT_TOPIC_K8S) == 0) {
    handleK8s(buf, length);
  } else if (strcmp(topic, MQTT_TOPIC_WEATHER) == 0) {
    handleWeather(buf, length);
  } else if (strncmp(topic, "msh/", 4) == 0) {
    handleMesh(topic, buf, length);
  }
}

static void ensureWifi() {
  if (WiFi.status() == WL_CONNECTED) {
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
  mqtt.setCallback(onMqtt);
  mqtt.setBufferSize(1536);
  if (mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD)) {
    mqtt.subscribe(MQTT_TOPIC_K8S);
    mqtt.subscribe(MQTT_TOPIC_WEATHER);
    mqtt.subscribe(MQTT_TOPIC_MESH);
    Serial.println("MQTT subscribed");
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("DeskMonitor display boot");

  pinMode(PIN_LCD_BL, OUTPUT);
  digitalWrite(PIN_LCD_BL, HIGH);
  pinMode(PIN_BOOT, INPUT_PULLUP);

  tft.init();
  tft.initDMA();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);
  tft.setBrightness(180);

  touchBegin();

  lv_init();
  lv_disp_draw_buf_init(&drawBuf, buf1, nullptr, SCREEN_W * DRAW_BUF_LINES);
  lv_disp_drv_init(&dispDrv);
  dispDrv.hor_res = SCREEN_W;
  dispDrv.ver_res = SCREEN_H;
  dispDrv.flush_cb = dispFlush;
  dispDrv.draw_buf = &drawBuf;
  lv_disp_drv_register(&dispDrv);

  lv_indev_drv_init(&indevDrv);
  indevDrv.type = LV_INDEV_TYPE_POINTER;
  indevDrv.read_cb = touchpadRead;
  lv_indev_drv_register(&indevDrv);

  uiBegin();
  uiSetLink(false, false);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void loop() {
  lv_timer_handler();
  uiTick();

  ensureWifi();
  ensureMqtt();
  if (mqtt.connected()) {
    mqtt.loop();
  }

  const bool wifi = WiFi.status() == WL_CONNECTED;
  const bool mqttOk = mqtt.connected();
  uiSetLink(wifi, mqttOk);

  if (millis() - lastUiRefresh > 1000) {
    lastUiRefresh = millis();
    mesh.node_count = countMeshNodes();
    uiApplyK8s(k8s);
    uiApplyWeather(weather);
    uiApplyMesh(mesh);
  }

  delay(5);
}
