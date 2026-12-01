# Suite-Vorlage t8rx | Kopf {{SHA8}} | abgeleitet von nachtest_2026-11-30\nt8rx_c9.yaml (Platzhalter: NAME, SHA8, KOMPONENTE, TIMEOUT)
# =====================================================================
#  Nachtest 2026-11-30 | T8 Empfaenger: loggt je Sekunde, ob Sensoren noch veroeffentlichen und welchen Wert
#  p zaehlt Proben vor den Filtern (on_raw_value); v = letzter veroeffentlichter Wert nach den Filtern (v1 = -1: Zeitablauf); fr = Rahmen (Kanal 32 wechselt).
# =====================================================================

esphome:
  name: {{NAME}}
  friendly_name: T8 Empfaenger Signalverlust
  includes:
    - dmx_nachtest.h
    - dmx_nachtest2.h
  on_loop:
    then:
      - lambda: |-
          nt_loop_probe();
          nt_frame_probe(id(dmx_bus), 32);
  on_boot:
    priority: -100
    then:
      - lambda: |-
          ESP_LOGI("dmxtest", "KONFIG: {{NAME}} Kopf {{SHA8}} | Sensoren K30, K30 mit timeout, K31");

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
  uart_num: 1
  tx_pin: 17
  rx_pin: 16
  rts_pin: 4
{{TIMEOUT}}

sensor:
  - platform: dmx
    dmx_id: dmx_bus
    channel: 30
    name: "K30"
    on_raw_value:
      then:
        - lambda: |-
            nt_s.pub[0]++;
    on_value:
      then:
        - lambda: |-
            nt_s.letzt[0] = std::isnan(x) ? -2.0f : x;
  - platform: dmx
    dmx_id: dmx_bus
    channel: 30
    name: "K30 b"
    on_raw_value:
      then:
        - lambda: |-
            nt_s.pub[1]++;
    on_value:
      then:
        - lambda: |-
            nt_s.letzt[1] = std::isnan(x) ? -2.0f : x;
  - platform: dmx
    dmx_id: dmx_bus
    channel: 31
    name: "K31"
    on_raw_value:
      then:
        - lambda: |-
            nt_s.pub[2]++;
    on_value:
      then:
        - lambda: |-
            nt_s.letzt[2] = std::isnan(x) ? -2.0f : x;

interval:
  - interval: 1s
    then:
      - lambda: |-
          nt_sens_bericht("T8");
