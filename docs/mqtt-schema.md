# DeskMonitor MQTT JSON schema

Shared contract for the desk display, the outdoor weather node, and any later
publisher of cluster metrics. Payloads are UTF-8 JSON objects. MQTT retain is
recommended for `k8s/summary` and `weather/outdoor` so the display has a value
after reconnect.

The display **consumes** `k8s/summary`. This repository does not publish that
topic.

## Topics

| Topic | Direction | Retain | Publisher | Subscriber |
| --- | --- | --- | --- | --- |
| `k8s/summary` | cluster → display | yes | later cluster publisher | desk display |
| `weather/outdoor` | weather node → display | yes | FireBeetle weather firmware | desk display |
| `msh/#` | Meshtastic gateway → display | no | existing home Meshtastic node | desk display |

Broker authentication is required. Firmware reads Wi-Fi and MQTT credentials from
a gitignored `include/secrets.h` copied from `include/secrets.example.h`.

## `k8s/summary`

```json
{
  "ts": 0,
  "cpu_pct": 0.0,
  "ram_pct": 0.0,
  "pods_running": 0,
  "pods_pending": 0,
  "pods_failed": 0,
  "nodes_ready": 0,
  "nodes_total": 0,
  "alerts": [
    {
      "severity": "warning",
      "name": "",
      "node": ""
    }
  ]
}
```

| Field | Type | Meaning |
| --- | --- | --- |
| `ts` | integer | Unix seconds when the snapshot was taken. `0` if unknown. |
| `cpu_pct` | number | Cluster CPU used, 0–100. |
| `ram_pct` | number | Cluster RAM used, 0–100. |
| `pods_running` | integer | Pods in Running. |
| `pods_pending` | integer | Pods in Pending. |
| `pods_failed` | integer | Pods in Failed. |
| `nodes_ready` | integer | Nodes with Ready=True. |
| `nodes_total` | integer | Known nodes. |
| `alerts` | array | Firing node or cluster alerts. Empty array when none. |
| `alerts[].severity` | string | `warning` or `critical`. |
| `alerts[].name` | string | Alert name. |
| `alerts[].node` | string | Node name, or `""` if the alert is not node-scoped. |

The display shows the first alert and treats the payload as stale after 60 seconds
without a new message.

## `weather/outdoor`

Published by the weather node after each wake. BME280 humidity is ignored; SHT41
is the temperature and humidity source.

```json
{
  "ts": 0,
  "temp_c": 0.0,
  "rh_pct": 0.0,
  "pressure_hpa": 0.0,
  "battery_v": 0.0,
  "battery_pct": 0,
  "heater": false
}
```

| Field | Type | Meaning |
| --- | --- | --- |
| `ts` | integer | Unix seconds from NTP. `0` if NTP failed. |
| `temp_c` | number | SHT41 temperature in °C after any heater cooldown. |
| `rh_pct` | number | SHT41 relative humidity, 0–100. |
| `pressure_hpa` | number | Barometric pressure from BME280 (default) or BMP390. |
| `battery_v` | number | Pack voltage at the FireBeetle battery connector. |
| `battery_pct` | integer | 0–100 from the selected chemistry curve. |
| `heater` | boolean | `true` if this sample ran an SHT41 heater cycle. |

The display treats the payload as stale after 20 minutes without a new message.

## `msh/#` (Meshtastic JSON)

The display subscribes to `msh/#` and parses **JSON** packets only. Topics that
do not contain `/json/` are ignored.

Typical JSON topic:

```text
msh/US/2/json/LongFast/!aabbccdd
```

Default Meshtastic root is `msh/<REGION>`. Set the home node's MQTT root / topic
prefix to `msh` if it is not already.

### Required gateway settings

On the existing ESP32 home node that bridges LoRa to this broker:

```text
mqtt.enabled = true
mqtt.json_enabled = true
mqtt.address = <broker LAN IP>
mqtt.username = <broker user>
mqtt.password = <broker password>
mqtt.root = msh
channel 0 uplink_enabled = true
```

CLI equivalent:

```bash
meshtastic --set mqtt.enabled true
meshtastic --set mqtt.json_enabled true
meshtastic --set mqtt.address 192.168.1.10
meshtastic --set mqtt.username mesh
meshtastic --set mqtt.password change-me
meshtastic --set mqtt.root msh
meshtastic --ch-index 0 --ch-set uplink_enabled true
```

Notes:

- JSON MQTT output is an ESP32 Meshtastic feature. nRF52 gateways cannot emit it.
- Meshtastic firmware 2.8 removed JSON MQTT. The display needs a gateway that
  still publishes `/2/json/` topics (firmware 2.7 or older, or another JSON
  bridge).
- JSON uplink is plaintext on the broker. Keep the broker on the LAN with
  authentication.

### JSON fields the display uses

Common envelope:

```json
{
  "id": 123456789,
  "channel": 0,
  "from": 2864434397,
  "to": 4294967295,
  "sender": "!aabbccdd",
  "timestamp": 0,
  "type": "text",
  "payload": {},
  "rssi": -70,
  "snr": 6.5
}
```

`rssi` and `snr` are optional. Official Meshtastic JSON often omits them; the
display shows signal stats only when those fields are present.

| `type` | Display use |
| --- | --- |
| `text` | Last message. `payload` may be a string or `{ "text": "..." }`. |
| `nodeinfo` | Counts the node as nearby. Optional `shortname` / `longname`. |
| `telemetry` | Counts the node as nearby. |
| `position` | Counts the node as nearby. |
| other JSON types | Count `from` as a nearby node. |

Nearby node count is the number of distinct `from` IDs seen on `msh/#` JSON in
the last 15 minutes.
