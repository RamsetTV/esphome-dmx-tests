# Suite-Vorlage dauer_rx (ENTWURF Dauerstufe, nicht gebaut/erprobt) = t14rx + Zaehler | Kopf {{SHA8}} | abgeleitet von nachtest_2026-11-30\nt14rx.yaml (Platzhalter: NAME, SHA8, KOMPONENTE, TIMEOUT)
# Zwei per RDM einstellbare Kanaele (Sensor mit channel_id auf Template-Zahl, PID 0x8001/0x8002), dazu feste Sensoren K30/K60 (PID 0x8003/0x8004, nur GET).
# Zeile je Sekunde: T14RX: sek kanalA kanalB dynA dynB k30 k60 uptime_ms (-2 = NaN, -9 = noch nie).
esphome:
  name: {{NAME}}
  friendly_name: Dauer Empfaenger RDM
  includes:
    - dmx_nachtest.h
  on_boot:
    priority: -100
    then:
      - lambda: |-
          ESP_LOGI("dmxtest", "KONFIG: {{NAME}} Kopf {{SHA8}} | PR23522 cacef21a, rdm true, 2 dyn Kanaele + K30/K60");

esp32:
  board: esp32dev
  framework:
    type: esp-idf

logger:
  level: DEBUG
  baud_rate: 0
  logs:
    sensor: INFO
    dmx: DEBUG

wifi:
  ssid: !secret wifi_ssid
  password: !secret wifi_password
  reboot_timeout: 0s

api:
  reboot_timeout: 0s

ota:
  - platform: esphome
  - platform: web_server

web_server:
  port: 80

dmx:
  id: dmx_bus
  mode: rx
  uart_num: 1
  tx_pin: 17
  rx_pin: 16
  rts_pin: 4
  rdm: true

globals:
  - id: rx_frames
    type: uint32_t
    initial_value: '0'
  - id: wert_a
    type: float
    initial_value: '-9'
  - id: wert_b
    type: float
    initial_value: '-9'
  - id: sek
    type: uint32_t
    initial_value: '0'

number:
  - platform: template
    id: kanal_a
    name: "Kanal A"
    optimistic: true
    min_value: 1
    max_value: 512
    step: 1
    initial_value: 30
  - platform: template
    id: kanal_b
    name: "Kanal B"
    optimistic: true
    min_value: 1
    max_value: 512
    step: 1
    initial_value: 60

sensor:
  - platform: dmx
    dmx_id: dmx_bus
    channel_id: kanal_a
    name: "Dyn A"
    id: sdyn_a
    on_raw_value:
      then:
        - lambda: 'id(wert_a) = std::isnan(x) ? -2.0f : x;'
  - platform: dmx
    dmx_id: dmx_bus
    channel_id: kanal_b
    name: "Dyn B"
    id: sdyn_b
    on_raw_value:
      then:
        - lambda: 'id(wert_b) = std::isnan(x) ? -2.0f : x;'
  - platform: dmx
    dmx_id: dmx_bus
    channel: 30
    name: "K30"
    id: s30
    on_raw_value:
      then:
        - lambda: 'id(rx_frames)++;'
  - platform: dmx
    dmx_id: dmx_bus
    channel: 60
    name: "K60"
    id: s60

interval:
  - interval: 1s
    then:
      - lambda: |-
          id(sek)++;
          ESP_LOGI("dmxtest", "T14RX: sek=%u kanalA=%.0f kanalB=%.0f dynA=%.0f dynB=%.0f k30=%.0f k60=%.0f uptime_ms=%u", (unsigned) id(sek),
                   std::isnan(id(kanal_a).state) ? -2.0f : id(kanal_a).state, std::isnan(id(kanal_b).state) ? -2.0f : id(kanal_b).state,
                   id(wert_a), id(wert_b),
                   std::isnan(id(s30).state) ? -2.0f : id(s30).state, std::isnan(id(s60).state) ? -2.0f : id(s60).state, (unsigned) millis());
  - interval: 10s
    then:
      - lambda: |-
          ESP_LOGI("dmxtest", "DAUER: sek=%u uptime_ms=%u heap=%u minheap=%u rx_frames=%u", (unsigned) id(sek), (unsigned) millis(),
                   (unsigned) esp_get_free_heap_size(), (unsigned) esp_get_minimum_free_heap_size(), (unsigned) id(rx_frames));
