# Suite-Vorlage t9tx | Kopf {{SHA8}} | abgeleitet von nachtest_2026-11-30\nt9tx_c9.yaml (Platzhalter: NAME, SHA8, KOMPONENTE, TIMEOUT)
# =====================================================================
#  Nachtest 2026-11-30 | T9 Sender: Hub mode tx OHNE Licht und OHNE Zahl, nur set_slot(30, Zaehler) aus einem Lambda je Sekunde
# =====================================================================

esphome:
  name: {{NAME}}
  friendly_name: T9 Hub ohne Licht
  includes:
    - dmx_nachtest.h
    - dmx_nachtest2.h
  on_loop:
    then:
      - lambda: |-
          nt_loop_probe();
  on_boot:
    priority: -100
    then:
      - lambda: |-
          ESP_LOGI("dmxtest", "KONFIG: {{NAME}} Kopf {{SHA8}} | Hub tx ohne Licht/Zahl, set_slot(30) je 1 s");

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

interval:
  - interval: 1s
    then:
      - lambda: |-
          nt_nebelwache(id(dmx_bus));
          static uint8_t zaehler = 0;
          zaehler = (uint8_t) (zaehler % 200 + 10);
          id(dmx_bus).set_slot(30, zaehler);
          ESP_LOGI("dmxtest", "SENDER9: set_slot(30, %u)", (unsigned) zaehler);
