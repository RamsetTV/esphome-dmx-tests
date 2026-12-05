# Suite-Vorlage t10tx | Kopf {{SHA8}} | abgeleitet von nachtest_2026-11-30\nt10tx_c9.yaml (Platzhalter: NAME, SHA8, KOMPONENTE, TIMEOUT)
# GESPERRTER BEREICH: Kanal 1-13 werden nie beschrieben (nur 30/60), nt_nebelwache prueft es jede Sekunde.
esphome:
  name: {{NAME}}
  friendly_name: T10 Sender Zahl
  includes:
    - dmx_nachtest.h
  on_boot:
    priority: -100
    then:
      - lambda: |-
          ESP_LOGI("dmxtest", "KONFIG: {{NAME}} Kopf {{SHA8}} | number Kanal 30 + 60");

esp32:
  board: esp32dev
  framework:
    type: esp-idf

logger:
  level: DEBUG
  baud_rate: 0
  logs:
    sensor: INFO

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
  mode: tx
  uart_num: 1
  tx_pin: 17
  rx_pin: 16
  rts_pin: 4

number:
  - platform: dmx
    dmx_id: dmx_bus
    channels:
      - channel: 30
        name: "N30"
        id: n30
      - channel: 60
        name: "N60"
        id: n60

interval:
  - interval: 1s
    then:
      - lambda: |-
          nt_nebelwache(id(dmx_bus));
          ESP_LOGI("dmxtest", "T10TX: n30=%.1f n60=%.1f tx30=%u tx60=%u", id(n30).state, id(n60).state,
                   (unsigned) id(dmx_bus).get_tx_channel(30), (unsigned) id(dmx_bus).get_tx_channel(60));
