# DeskMonitor

USB-powered round desk display that swipes between three MQTT dashboards:

1. Kubernetes cluster summary (`k8s/summary`)
2. Outdoor weather (`weather/outdoor`)
3. Meshtastic mesh (`msh/#`)

This repository contains the two device firmwares and the shared MQTT JSON
schema. Cluster manifests and the `k8s/summary` publisher live in a separate
Kubernetes project. The display only consumes that topic.

Schema: [docs/mqtt-schema.md](docs/mqtt-schema.md)

## Layout

| Path | Contents |
| --- | --- |
| `firmware/weather-node/` | PlatformIO Arduino firmware for the FireBeetle 2 ESP32-C6 |
| `firmware/desk-display/` | PlatformIO Arduino firmware for the ESP32-2424S012C_I (LovyanGFX + LVGL) |
| `docs/mqtt-schema.md` | JSON contract for `k8s/summary`, `weather/outdoor`, and `msh/#` |

## Credentials

```bash
cp firmware/weather-node/include/secrets.example.h firmware/weather-node/include/secrets.h
cp firmware/desk-display/include/secrets.example.h firmware/desk-display/include/secrets.h
```

Edit both `secrets.h` files with Wi-Fi and MQTT values. Those files are gitignored.
If `secrets.h` is missing, the firmware compiles against the example placeholders.

## Build and flash

Install [PlatformIO Core](https://platformio.org/install/cli).

Weather node (FireBeetle 2 ESP32-C6):

```bash
cd firmware/weather-node
pio run
pio run -t upload
pio device monitor
```

BMP390 instead of BME280:

```bash
PLATFORMIO_BUILD_FLAGS='-DPRESSURE_SENSOR_BMP390=1' pio run
```

LiFePO4 battery curve instead of the default 3.7 V LiPo curve. LiFePO4 needs a
charge path other than the FireBeetle stock CN3165 4.2 V charger:

```bash
PLATFORMIO_BUILD_FLAGS='-DBATTERY_CHEMISTRY=BATTERY_LIFEPO4' pio run
```

Desk display (ESP32-2424S012C_I). The firmware uses the `huge_app.csv` partition
table so LovyanGFX and LVGL fit in the 4 MB flash. Hold BOOT, tap RESET, then
release BOOT if the board does not enter download mode on its own:

```bash
cd firmware/desk-display
pio run
pio run -t upload
pio device monitor
```

Swipe left or right on the round panel to change dashboards.

## MQTT topics

| Topic | Payload |
| --- | --- |
| `k8s/summary` | Cluster CPU, RAM, pod health, node alerts. Display consumes; this repo does not publish. |
| `weather/outdoor` | Retained weather JSON from the outdoor node, every 8 minutes. |
| `msh/#` | Meshtastic JSON from the home gateway. Enable JSON and set topic prefix `msh`. |

The Meshtastic home node needs MQTT enabled, **JSON enabled**, and topic prefix
`msh`. Details are in [docs/mqtt-schema.md](docs/mqtt-schema.md).

## Hardware assumptions to confirm

- Desk display pin map: GC9A01 SCLK=6 MOSI=7 DC=2 CS=10 BL=3; CST816D SDA=4 SCL=5 INT=0 RST=1. Some 2424S012 revisions differ.
- Weather I2C: SDA=GPIO19, SCL=GPIO20. Battery ADC is the onboard divider on GPIO0.
- Pressure sensor default is BME280 at 0x76/0x77. SHT41 is 0x44.
- Battery chemistry default in firmware is 3.7 V LiPo, matching the FireBeetle stock CN3165 4.2 V charger. LiFePO4 remains a compile-time option and needs a different charge path; the stock CN3165 is not safe for LiFePO4.
- Broker host/port in `secrets.h` must match the LAN MQTT broker from the Kubernetes project (NodePort vs LoadBalancer).
