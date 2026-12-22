#include "ui.h"

#include <Arduino.h>
#include <lvgl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "config.h"

static lv_obj_t *tileview;
static lv_obj_t *tiles[3];
static lv_obj_t *pageDots[3];

static lv_obj_t *k8sArcCpu;
static lv_obj_t *k8sArcRam;
static lv_obj_t *k8sCpuLabel;
static lv_obj_t *k8sRamLabel;
static lv_obj_t *k8sPodsLabel;
static lv_obj_t *k8sAlertLabel;
static lv_obj_t *k8sStatus;

static lv_obj_t *wxArcTemp;
static lv_obj_t *wxTempLabel;
static lv_obj_t *wxMetaLabel;
static lv_obj_t *wxBattLabel;
static lv_obj_t *wxStatus;

static lv_obj_t *meshArc;
static lv_obj_t *meshCountLabel;
static lv_obj_t *meshSignalLabel;
static lv_obj_t *meshMsgLabel;
static lv_obj_t *meshStatus;

static int currentPage = 0;
static bool wifiOk = false;
static bool mqttOk = false;

static lv_color_t colBg() { return lv_color_hex(0x071018); }
static lv_color_t colFg() { return lv_color_hex(0xE8F1F8); }
static lv_color_t colMuted() { return lv_color_hex(0x8AA0B2); }
static lv_color_t colAccent() { return lv_color_hex(0x3DDC97); }
static lv_color_t colWarn() { return lv_color_hex(0xF4B942); }
static lv_color_t colBad() { return lv_color_hex(0xFF5A5F); }
static lv_color_t colTrack() { return lv_color_hex(0x1B2A36); }

static lv_obj_t *makeScreenBase(lv_obj_t *parent, const char *title) {
  lv_obj_set_style_bg_color(parent, colBg(), 0);
  lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(parent, 0, 0);
  lv_obj_clear_flag(parent, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *titleLbl = lv_label_create(parent);
  lv_label_set_text(titleLbl, title);
  lv_obj_set_style_text_color(titleLbl, colMuted(), 0);
  lv_obj_set_style_text_font(titleLbl, &lv_font_montserrat_14, 0);
  lv_obj_align(titleLbl, LV_ALIGN_TOP_MID, 0, 22);
  return titleLbl;
}

static lv_obj_t *makeArc(lv_obj_t *parent, lv_color_t color, int size) {
  lv_obj_t *arc = lv_arc_create(parent);
  lv_obj_set_size(arc, size, size);
  lv_arc_set_rotation(arc, 135);
  lv_arc_set_bg_angles(arc, 0, 270);
  lv_arc_set_range(arc, 0, 100);
  lv_arc_set_value(arc, 0);
  lv_obj_remove_style(arc, NULL, LV_PART_KNOB);
  lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(arc, 10, LV_PART_MAIN);
  lv_obj_set_style_arc_width(arc, 10, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(arc, colTrack(), LV_PART_MAIN);
  lv_obj_set_style_arc_color(arc, color, LV_PART_INDICATOR);
  lv_obj_center(arc);
  return arc;
}

static void styleValue(lv_obj_t *label, const lv_font_t *font) {
  lv_obj_set_style_text_color(label, colFg(), 0);
  lv_obj_set_style_text_font(label, font, 0);
  lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
}

static void updateDots() {
  for (int i = 0; i < 3; ++i) {
    lv_obj_set_style_bg_color(pageDots[i], i == currentPage ? colAccent() : colTrack(),
                              0);
  }
}

static void refreshLinkLabels() {
  const char *text = !wifiOk ? "Wi-Fi down" : (!mqttOk ? "MQTT down" : "");
  lv_label_set_text(k8sStatus, text);
  lv_label_set_text(wxStatus, text);
  lv_label_set_text(meshStatus, text);
}

static void buildK8s(lv_obj_t *tile) {
  makeScreenBase(tile, "CLUSTER");
  k8sArcCpu = makeArc(tile, colAccent(), 196);
  k8sArcRam = makeArc(tile, lv_color_hex(0x4DA3FF), 164);

  k8sCpuLabel = lv_label_create(tile);
  styleValue(k8sCpuLabel, &lv_font_montserrat_28);
  lv_label_set_text(k8sCpuLabel, "--%");
  lv_obj_align(k8sCpuLabel, LV_ALIGN_CENTER, 0, -16);

  k8sRamLabel = lv_label_create(tile);
  styleValue(k8sRamLabel, &lv_font_montserrat_14);
  lv_label_set_text(k8sRamLabel, "RAM --%");
  lv_obj_align(k8sRamLabel, LV_ALIGN_CENTER, 0, 14);

  k8sPodsLabel = lv_label_create(tile);
  styleValue(k8sPodsLabel, &lv_font_montserrat_14);
  lv_obj_set_style_text_color(k8sPodsLabel, colMuted(), 0);
  lv_label_set_text(k8sPodsLabel, "pods --");
  lv_obj_align(k8sPodsLabel, LV_ALIGN_CENTER, 0, 36);

  k8sAlertLabel = lv_label_create(tile);
  lv_obj_set_width(k8sAlertLabel, 180);
  lv_label_set_long_mode(k8sAlertLabel, LV_LABEL_LONG_WRAP);
  styleValue(k8sAlertLabel, &lv_font_montserrat_14);
  lv_label_set_text(k8sAlertLabel, "waiting for k8s/summary");
  lv_obj_align(k8sAlertLabel, LV_ALIGN_BOTTOM_MID, 0, -40);

  k8sStatus = lv_label_create(tile);
  styleValue(k8sStatus, &lv_font_montserrat_14);
  lv_obj_set_style_text_color(k8sStatus, colWarn(), 0);
  lv_label_set_text(k8sStatus, "");
  lv_obj_align(k8sStatus, LV_ALIGN_TOP_MID, 0, 40);
}

static void buildWeather(lv_obj_t *tile) {
  makeScreenBase(tile, "OUTDOOR");
  wxArcTemp = makeArc(tile, lv_color_hex(0xFF8A4C), 196);

  wxTempLabel = lv_label_create(tile);
  styleValue(wxTempLabel, &lv_font_montserrat_28);
  lv_label_set_text(wxTempLabel, "--.- C");
  lv_obj_align(wxTempLabel, LV_ALIGN_CENTER, 0, -10);

  wxMetaLabel = lv_label_create(tile);
  styleValue(wxMetaLabel, &lv_font_montserrat_14);
  lv_obj_set_style_text_color(wxMetaLabel, colMuted(), 0);
  lv_label_set_text(wxMetaLabel, "RH --%   ---- hPa");
  lv_obj_align(wxMetaLabel, LV_ALIGN_CENTER, 0, 22);

  wxBattLabel = lv_label_create(tile);
  styleValue(wxBattLabel, &lv_font_montserrat_14);
  lv_label_set_text(wxBattLabel, "battery --%");
  lv_obj_align(wxBattLabel, LV_ALIGN_BOTTOM_MID, 0, -42);

  wxStatus = lv_label_create(tile);
  styleValue(wxStatus, &lv_font_montserrat_14);
  lv_obj_set_style_text_color(wxStatus, colWarn(), 0);
  lv_label_set_text(wxStatus, "");
  lv_obj_align(wxStatus, LV_ALIGN_TOP_MID, 0, 40);
}

static void buildMesh(lv_obj_t *tile) {
  makeScreenBase(tile, "MESH");
  meshArc = makeArc(tile, lv_color_hex(0xC084FC), 196);

  meshCountLabel = lv_label_create(tile);
  styleValue(meshCountLabel, &lv_font_montserrat_28);
  lv_label_set_text(meshCountLabel, "0");
  lv_obj_align(meshCountLabel, LV_ALIGN_CENTER, 0, -16);

  meshSignalLabel = lv_label_create(tile);
  styleValue(meshSignalLabel, &lv_font_montserrat_14);
  lv_obj_set_style_text_color(meshSignalLabel, colMuted(), 0);
  lv_label_set_text(meshSignalLabel, "nodes nearby");
  lv_obj_align(meshSignalLabel, LV_ALIGN_CENTER, 0, 14);

  meshMsgLabel = lv_label_create(tile);
  lv_obj_set_width(meshMsgLabel, 180);
  lv_label_set_long_mode(meshMsgLabel, LV_LABEL_LONG_WRAP);
  styleValue(meshMsgLabel, &lv_font_montserrat_14);
  lv_label_set_text(meshMsgLabel, "waiting for msh/#");
  lv_obj_align(meshMsgLabel, LV_ALIGN_BOTTOM_MID, 0, -40);

  meshStatus = lv_label_create(tile);
  styleValue(meshStatus, &lv_font_montserrat_14);
  lv_obj_set_style_text_color(meshStatus, colWarn(), 0);
  lv_label_set_text(meshStatus, "");
  lv_obj_align(meshStatus, LV_ALIGN_TOP_MID, 0, 40);
}

void uiBegin() {
  lv_obj_t *scr = lv_scr_act();
  lv_obj_set_style_bg_color(scr, colBg(), 0);

  tileview = lv_tileview_create(scr);
  lv_obj_set_size(tileview, SCREEN_W, SCREEN_H);
  lv_obj_set_style_bg_color(tileview, colBg(), 0);
  lv_obj_set_scrollbar_mode(tileview, LV_SCROLLBAR_MODE_OFF);

  tiles[0] = lv_tileview_add_tile(tileview, 0, 0, LV_DIR_RIGHT);
  tiles[1] = lv_tileview_add_tile(tileview, 1, 0, LV_DIR_LEFT | LV_DIR_RIGHT);
  tiles[2] = lv_tileview_add_tile(tileview, 2, 0, LV_DIR_LEFT);
  buildK8s(tiles[0]);
  buildWeather(tiles[1]);
  buildMesh(tiles[2]);

  for (int i = 0; i < 3; ++i) {
    pageDots[i] = lv_obj_create(scr);
    lv_obj_set_size(pageDots[i], 8, 8);
    lv_obj_set_style_radius(pageDots[i], LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(pageDots[i], 0, 0);
    lv_obj_align(pageDots[i], LV_ALIGN_BOTTOM_MID, (i - 1) * 14, -18);
  }
  updateDots();
}

void uiTick() {
  const lv_obj_t *active = lv_tileview_get_tile_act(tileview);
  int page = currentPage;
  for (int i = 0; i < 3; ++i) {
    if (active == tiles[i]) {
      page = i;
      break;
    }
  }
  if (page != currentPage) {
    currentPage = page;
    updateDots();
  }
}

void uiNextPage() {
  if (currentPage < 2) {
    currentPage++;
    lv_obj_set_tile_id(tileview, currentPage, 0, LV_ANIM_ON);
    updateDots();
  }
}

void uiPrevPage() {
  if (currentPage > 0) {
    currentPage--;
    lv_obj_set_tile_id(tileview, currentPage, 0, LV_ANIM_ON);
    updateDots();
  }
}

void uiSetLink(bool wifi, bool mqtt) {
  wifiOk = wifi;
  mqttOk = mqtt;
  refreshLinkLabels();
}

void uiApplyK8s(const K8sSummary &data) {
  if (!data.valid) {
    return;
  }
  const bool stale = millis() - data.received_ms > STALE_MS_K8S;
  lv_arc_set_value(k8sArcCpu, (int)constrain(data.cpu_pct, 0, 100));
  lv_arc_set_value(k8sArcRam, (int)constrain(data.ram_pct, 0, 100));
  lv_label_set_text_fmt(k8sCpuLabel, "%d%%", (int)lroundf(data.cpu_pct));
  lv_label_set_text_fmt(k8sRamLabel, "RAM %d%%", (int)lroundf(data.ram_pct));
  lv_label_set_text_fmt(k8sPodsLabel, "%d run  %d pend  %d fail", data.pods_running,
                        data.pods_pending, data.pods_failed);

  if (data.alert_count <= 0) {
    lv_obj_set_style_text_color(k8sAlertLabel, colAccent(), 0);
    lv_label_set_text_fmt(k8sAlertLabel, "nodes %d/%d  no alerts", data.nodes_ready,
                          data.nodes_total);
  } else {
    const bool crit = strcmp(data.alert_severity, "critical") == 0;
    lv_obj_set_style_text_color(k8sAlertLabel, crit ? colBad() : colWarn(), 0);
    lv_label_set_text_fmt(k8sAlertLabel, "%s\n%s", data.alert_name,
                          data.alert_node[0] ? data.alert_node : "cluster");
  }
  if (stale && wifiOk && mqttOk) {
    lv_label_set_text(k8sStatus, "stale");
  } else {
    refreshLinkLabels();
  }
}

void uiApplyWeather(const WeatherOutdoor &data) {
  if (!data.valid) {
    return;
  }
  const bool stale = millis() - data.received_ms > STALE_MS_WEATHER;
  // Map -20..40 C onto the arc.
  const int arc = (int)constrain(((data.temp_c + 20.0f) / 60.0f) * 100.0f, 0, 100);
  lv_arc_set_value(wxArcTemp, arc);
  lv_label_set_text_fmt(wxTempLabel, "%.1f C", data.temp_c);
  lv_label_set_text_fmt(wxMetaLabel, "RH %.0f%%   %.0f hPa", data.rh_pct,
                        data.pressure_hpa);
  lv_label_set_text_fmt(wxBattLabel, "battery %d%%  %.2f V%s", data.battery_pct,
                        data.battery_v, data.heater ? "  heater" : "");
  lv_obj_set_style_text_color(
      wxBattLabel, data.battery_pct < 20 ? colBad() : colFg(), 0);
  if (stale && wifiOk && mqttOk) {
    lv_label_set_text(wxStatus, "stale");
  } else {
    refreshLinkLabels();
  }
}

void uiApplyMesh(const MeshState &data) {
  lv_arc_set_value(meshArc, constrain(data.node_count * 8, 0, 100));
  lv_label_set_text_fmt(meshCountLabel, "%d", data.node_count);
  if (data.have_signal) {
    lv_label_set_text_fmt(meshSignalLabel, "SNR %.1f  RSSI %d", data.last_snr,
                          data.last_rssi);
  } else {
    lv_label_set_text(meshSignalLabel, "nodes nearby");
  }
  if (data.last_text[0]) {
    lv_label_set_text_fmt(meshMsgLabel, "%s\n%s",
                          data.last_from[0] ? data.last_from : "mesh",
                          data.last_text);
  } else {
    lv_label_set_text(meshMsgLabel, data.valid ? "no text yet" : "waiting for msh/#");
  }
}

int uiPage() { return currentPage; }
