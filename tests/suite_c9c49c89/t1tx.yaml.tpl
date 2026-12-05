# Suite-Vorlage t1tx | Kopf {{SHA8}} | abgeleitet von nachtest_2026-11-30\nt1tx_c9d.yaml (Platzhalter: NAME, SHA8, KOMPONENTE, TIMEOUT)
# =====================================================================
#  Nachtest 2026-11-30 | T1 Fade (Sender)
#  T1: drei Lichter fahren im 40-s-Takt mit 8 s Uebergang hoch und herunter; misst, wie lange das Hauptprogramm gehalten wird. Protokollstufe dmx INFO wie im Antrag ("Light write").
#  GESPERRTER BEREICH: DMX-Kanal 1-13 (Startadresse 1) ist fuer ein anderes Geraet reserviert. Diese Firmware beschreibt NUR Kanaele ab 30;
#  nt_nebelwache() prueft jede Sekunde, dass 1-13 im Sendepuffer 0 sind, und setzt sie sonst auf 0.
# =====================================================================

esphome:
  name: {{NAME}}
  friendly_name: T1 Fade nachher (Sender)
  includes:
    - dmx_nachtest.h
  on_loop:
    then:
      - lambda: nt_loop_probe();
  on_boot:
    priority: -100
    then:
      - lambda: |-
          ESP_LOGI("dmxtest", "KONFIG: {{NAME}} Kopf {{SHA8}} | default_transition_length 8s | tx_interval 25ms (Vorgabe) | Zyklus 40 s");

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

light:
  - platform: dmx
    id: l_dim
    name: "DMX Dimmer"
    dmx_id: dmx_bus
    first_channel: 30
    type: dimmer
    gamma_correct: 1.0
    default_transition_length: 8s
    restore_mode: ALWAYS_OFF
  - platform: dmx
    id: l_rgb
    name: "DMX RGB"
    dmx_id: dmx_bus
    first_channel: 50
    type: rgb
    gamma_correct: 1.0
    default_transition_length: 8s
    restore_mode: ALWAYS_OFF
  - platform: dmx
    id: l_rgbw
    name: "DMX RGBW"
    dmx_id: dmx_bus
    first_channel: 60
    type: rgbw
    gamma_correct: 1.0
    default_transition_length: 8s
    restore_mode: ALWAYS_OFF

interval:
  - interval: 1s
    then:
      - lambda: |-
          nt_nebelwache(id(dmx_bus));
          static int32_t start = -1;
          const int32_t s = (int32_t) (millis() / 1000);
          if (start < 0) start = s;
          const int32_t t = (s - start) % 40;
          if (t == 0) {
            ESP_LOGI("dmxtest", "PHASE fade_auf (Uebergang 8s)");
          { auto c = id(l_dim).make_call(); c.set_state(true); c.set_brightness(1.0f); c.perform(); }
          { auto c = id(l_rgb).make_call(); c.set_state(true); c.set_brightness(1.0f); c.set_rgb(1.0f, 0.5f, 0.0f); c.perform(); }
          { auto c = id(l_rgbw).make_call(); c.set_state(true); c.set_brightness(1.0f); c.set_rgb(0.5f, 1.0f, 0.0f); c.set_white(1.0f); c.perform(); }
          } else if (t == 10) {
            ESP_LOGI("dmxtest", "PHASE ruhe_hoch");
          } else if (t == 20) {
            ESP_LOGI("dmxtest", "PHASE fade_ab (Uebergang 8s)");
          { auto c = id(l_dim).make_call(); c.set_state(false); c.perform(); }
          { auto c = id(l_rgb).make_call(); c.set_state(false); c.perform(); }
          { auto c = id(l_rgbw).make_call(); c.set_state(false); c.perform(); }
          } else if (t == 30) {
            ESP_LOGI("dmxtest", "PHASE ruhe_tief");
          }
