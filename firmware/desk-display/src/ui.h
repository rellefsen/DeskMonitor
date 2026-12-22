#pragma once

#include <Arduino.h>

struct K8sSummary {
  bool valid;
  uint32_t received_ms;
  uint32_t ts;
  float cpu_pct;
  float ram_pct;
  int pods_running;
  int pods_pending;
  int pods_failed;
  int nodes_ready;
  int nodes_total;
  int alert_count;
  char alert_severity[16];
  char alert_name[40];
  char alert_node[24];
};

struct WeatherOutdoor {
  bool valid;
  uint32_t received_ms;
  uint32_t ts;
  float temp_c;
  float rh_pct;
  float pressure_hpa;
  float battery_v;
  int battery_pct;
  bool heater;
};

struct MeshState {
  bool valid;
  uint32_t received_ms;
  int node_count;
  float last_snr;
  int last_rssi;
  bool have_signal;
  char last_from[20];
  char last_text[96];
};

void uiBegin();
void uiTick();
void uiNextPage();
void uiPrevPage();
void uiSetLink(bool wifi, bool mqtt);
void uiApplyK8s(const K8sSummary &data);
void uiApplyWeather(const WeatherOutdoor &data);
void uiApplyMesh(const MeshState &data);
int uiPage();
