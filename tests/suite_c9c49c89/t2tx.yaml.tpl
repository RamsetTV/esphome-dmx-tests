# Suite-Vorlage t2tx | Kopf {{SHA8}} | abgeleitet von nachtest_2026-11-30\nt2tx_c9d.yaml (Platzhalter: NAME, SHA8, KOMPONENTE, TIMEOUT)
# =====================================================================
#  Nachtest 2026-11-30 | T2 tx_interval (Sender)
#  T2: tx_interval 1s. 60-s-Takt: 8 s Fade hoch (6 s), ruhig, 8 s Fade herunter, ruhig. Der Empfaenger zaehlt Rahmen je Sekunde je Phase.
#  GESPERRTER BEREICH: DMX-Kanal 1-13 (Startadresse 1) ist fuer ein anderes Geraet reserviert. Diese Firmware beschreibt NUR Kanaele ab 30;
#  nt_nebelwache() prueft jede Sekunde, dass 1-13 im Sendepuffer 0 sind, und setzt sie sonst auf 0.
# =====================================================================

esphome:
  name: {{NAME}}
  friendly_name: T2 tx_interval nachher (Sender)
  includes:
    - dmx_nachtest.h
  on_loop:
    then:
      - lambda: nt_loop_probe();
  on_boot:
    priority: -100
    then:
      - lambda: |-
          ESP_LOGI("dmxtest", "KONFIG: {{NAME}} Kopf {{SHA8}} | default_transition_length 6s | tx_interval 1s | Zyklus 60 s");

{{KOMPONENTE}}

esp32:
  board: esp32dev
  framework:
    type: esp-idf

logger:
  level: DEBUG
  baud_rate: 0                # keine Ausgabe ueber die serielle Schnittstelle: ihre Wartezeit soll die Messung nicht verfaelschen
  logs:
    light: INFO
    number: INFO
    dmx: INFO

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

# ESPHome-eigene Laufzeitstatistik je Komponente (Zeile "dmx: count=..., avg=..., max=...") alle 5 s
runtime_stats:
  log_interval: 5s

dmx:
  id: dmx_bus
  mode: tx
  uart_num: 1
  tx_pin: 17
  rx_pin: 16
  rts_pin: 4
  tx_interval: 1s

light:
  - platform: dmx
    id: l_dim
    name: "DMX Dimmer"
    dmx_id: dmx_bus
    first_channel: 30
    type: dimmer
    gamma_correct: 1.0
    default_transition_length: 6s
    restore_mode: ALWAYS_OFF

interval:
  - interval: 1s
    then:
      - lambda: |-
          nt_nebelwache(id(dmx_bus));
          static int32_t start = -1;
          const int32_t s = (int32_t) (millis() / 1000);
          if (start < 0) start = s;
          const int32_t t = (s - start) % 60;
          if (t == 0) {
            ESP_LOGI("dmxtest", "PHASE fade_auf (Uebergang 6s)");
          { auto c = id(l_dim).make_call(); c.set_state(true); c.set_brightness(1.0f); c.perform(); }
          } else if (t == 8) {
            ESP_LOGI("dmxtest", "PHASE ruhe_hoch");
          } else if (t == 30) {
            ESP_LOGI("dmxtest", "PHASE fade_ab (Uebergang 6s)");
          { auto c = id(l_dim).make_call(); c.set_state(false); c.perform(); }
          } else if (t == 38) {
            ESP_LOGI("dmxtest", "PHASE ruhe_tief");
          }
