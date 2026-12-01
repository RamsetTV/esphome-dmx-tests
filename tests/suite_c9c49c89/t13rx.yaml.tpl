# Suite-Vorlage t13rx | Kopf {{SHA8}} | abgeleitet von nachtest_2026-11-30\nt13rx_u2.yaml (Platzhalter: NAME, SHA8, KOMPONENTE, TIMEOUT)
# Zeile je Sekunde: kanal, dyn (letzter Wert, -2 = NaN, -9 = noch nie), pub = Veroeffentlichungen dyn in dieser Sekunde, k30, k60.
esphome:
  name: {{NAME}}
  friendly_name: T10 Empfaenger Kanalwahl
  on_boot:
    priority: -100
    then:
      - lambda: |-
          ESP_LOGI("dmxtest", "KONFIG: {{NAME}} Kopf {{SHA8}} | sensor channel_id + K30/K60");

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
  mode: rx
  uart_num: 2
  tx_pin: 17
  rx_pin: 16
  rts_pin: 4

globals:
  - id: pub_dyn
    type: uint32_t
    initial_value: '0'
  - id: wert_dyn
    type: float
    initial_value: '-9'

number:
  - platform: template
    id: kanal
    name: "Kanal"
    optimistic: true
    min_value: 0
    max_value: 600
    step: 0.5
    initial_value: 30

sensor:
  - platform: dmx
    dmx_id: dmx_bus
    channel: 30
    name: "K30"
    id: s30
  - platform: dmx
    dmx_id: dmx_bus
    channel: 60
    name: "K60"
    id: s60
  - platform: dmx
    dmx_id: dmx_bus
    channel_id: kanal
    name: "Dyn"
    id: sdyn
    on_raw_value:
      then:
        - lambda: |-
            id(pub_dyn)++;
            id(wert_dyn) = std::isnan(x) ? -2.0f : x;

interval:
  - interval: 1s
    then:
      - lambda: |-
          static uint32_t vor = 0;
          const uint32_t p = id(pub_dyn) - vor;
          vor = id(pub_dyn);
          ESP_LOGI("dmxtest", "T10RX: kanal=%.1f dyn=%.0f pub=%u k30=%.0f k60=%.0f", id(kanal).state, id(wert_dyn), (unsigned) p,
                   std::isnan(id(s30).state) ? -2.0f : id(s30).state, std::isnan(id(s60).state) ? -2.0f : id(s60).state);
