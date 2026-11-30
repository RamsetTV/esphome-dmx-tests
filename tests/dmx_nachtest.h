// Helper functions of the follow-up tests of 2026-11-30 (pull request #23521, component `dmx` UNCHANGED).
//
// nt_loop_probe():  called once per pass of the main loop from on_loop; measures the interval between two calls
//                   (= duration of a whole pass including all components and the idle wait).
//                   Writes one line "[dmxtest] LOOP: ..." per second. ESPHome itself warns only above 50 ms.
// nt_nebelwache():  checks that DMX slots 1 to 13 of the send buffer are 0 (the test senders do not write these slots).
//                   Otherwise an error line is written AND the buffer is set to 0 there.
#pragma once
#include <cstdint>
#include <cstdio>
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esphome/components/dmx/dmx.h"
#include "esphome/components/wifi/wifi_component.h"
#include "esp_system.h"
#include <cmath>

struct NtLoopProbe {
  uint32_t letzte_us = 0;
  uint32_t t_bericht = 0;
  uint32_t n = 0;              // intervals in the window (1 s)
  uint64_t summe_us = 0;
  uint32_t max_us = 0;
  uint32_t ueber30 = 0, ueber50 = 0, ueber100 = 0;
  uint32_t gesamt_max_us = 0;
  uint32_t wache_pruefungen = 0, wache_verletzt = 0;
};

static NtLoopProbe nt_probe;

static inline void nt_loop_probe() {
  NtLoopProbe &p = nt_probe;
  const uint32_t jetzt_us = esphome::micros();
  const uint32_t jetzt_ms = esphome::millis();
  if (p.letzte_us != 0) {
    const uint32_t d = jetzt_us - p.letzte_us;
    p.n++;
    p.summe_us += d;
    if (d > p.max_us) p.max_us = d;
    if (d > p.gesamt_max_us) p.gesamt_max_us = d;
    if (d > 30000) p.ueber30++;
    if (d > 50000) p.ueber50++;
    if (d > 100000) p.ueber100++;
  }
  p.letzte_us = jetzt_us;
  if (p.t_bericht == 0) p.t_bericht = jetzt_ms;
  if (jetzt_ms - p.t_bericht >= 1000) {
    ESP_LOGI("dmxtest", "LOOP: n=%u mittel=%.2f ms max=%.2f ms ueber30=%u ueber50=%u ueber100=%u gesamtmax=%.2f ms",
             (unsigned) p.n, p.n ? (double) p.summe_us / p.n / 1000.0 : 0.0, p.max_us / 1000.0, (unsigned) p.ueber30,
             (unsigned) p.ueber50, (unsigned) p.ueber100, p.gesamt_max_us / 1000.0);
    p.t_bericht = jetzt_ms;
    p.n = 0; p.summe_us = 0; p.max_us = 0; p.ueber30 = p.ueber50 = p.ueber100 = 0;
  }
}

// Slots 1-13 must stay 0 in the send buffer. Called every 1 s; "ok" is logged only every 5th check.
static inline void nt_nebelwache(esphome::dmx::DMXComponent *d) {
  NtLoopProbe &p = nt_probe;
  unsigned summe = 0;
  for (uint16_t c = 1; c <= 13; c++) summe += d->get_tx_channel(c);
  p.wache_pruefungen++;
  if (summe != 0) {
    static const uint8_t nullen[13] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    d->set_slots(1, nullen, 13);
    p.wache_verletzt++;
    ESP_LOGE("dmxtest", "NEBELWACHE VERLETZT: Kanaele 1-13 waren nicht 0 (Summe %u) - auf 0 gesetzt (Verletzungen %u)", summe,
             (unsigned) p.wache_verletzt);
  } else if (p.wache_pruefungen % 5 == 1) {
    ESP_LOGI("dmxtest", "NEBELWACHE: ok, Kanaele 1-13 sind 0 (%u Pruefungen, Verletzungen %u)", (unsigned) p.wache_pruefungen,
             (unsigned) p.wache_verletzt);
  }
}


// ---------------------------------------------------------------- receiver side (T3 / T5 / T6), new on 2026-11-30 for the new head 95ed3eb7
// The sender (followup_t3_tx) writes a counter to slot 32 that changes with every frame. If it changes between two passes of the
// receiver loop, a new frame has arrived (the component fetches at most one packet per pass). This counts frames in BOTH versions,
// even where unchanged values are not published.
struct NtRx {
  uint8_t letzter_k32 = 0;
  bool k32_gesehen = false;
  uint32_t pkt = 0, pkt_vor = 0;
  uint32_t pub[16] = {0};
  uint32_t pub_vor = 0;
  float letzter_wert[3] = {NAN, NAN, NAN};
  uint32_t sek = 0;
};
static NtRx nt_rx;

static inline void nt_rx_pkt_probe(esphome::dmx::DMXComponent *d) {
  const uint8_t v = d->get_rx_channel(32);
  if (nt_rx.k32_gesehen && v != nt_rx.letzter_k32) nt_rx.pkt++;
  nt_rx.letzter_k32 = v;
  nt_rx.k32_gesehen = true;
}

// every published sample (on_raw_value, before the filters)
static inline void nt_pub_zaehlen(int tag, float) {
  if (tag >= 0 && tag < 16) nt_rx.pub[tag]++;
}

// output only when the value after the filters changes (T3/T5): tag 0 = A30, 1 = B30, 2 = D31
static inline void nt_sensor_wert(int tag, float x) {
  static const char *n[3] = {"A30", "B30", "D31"};
  if (tag < 0 || tag > 2) return;
  const float l = nt_rx.letzter_wert[tag];
  if (std::isnan(l) || l != x) {
    ESP_LOGI("dmxtest", "SENSOR %s: %.1f", n[tag], x);
    nt_rx.letzter_wert[tag] = x;
  }
}

// T3/T5: once per second, TOTALS since start
static inline void nt_sekundenbericht() {
  ESP_LOGI("dmxtest", "PUB: A30=%u B30=%u D31=%u PKT=%u", (unsigned) nt_rx.pub[0], (unsigned) nt_rx.pub[1], (unsigned) nt_rx.pub[2],
           (unsigned) nt_rx.pkt);
}

// T6: once per second, values PER SECOND (pub = sum of all sensors)
static inline void nt_t6_bericht() {
  uint32_t summe = 0;
  for (int i = 0; i < 16; i++) summe += nt_rx.pub[i];
  const uint32_t pub = summe - nt_rx.pub_vor, pkt = nt_rx.pkt - nt_rx.pkt_vor;
  nt_rx.pub_vor = summe;
  nt_rx.pkt_vor = nt_rx.pkt;
  nt_rx.sek++;
  int rssi = 0;
  if (esphome::wifi::global_wifi_component != nullptr) rssi = esphome::wifi::global_wifi_component->wifi_rssi();
  ESP_LOGI("dmxtest", "T6: sek=%u pub=%u pkt=%u heap=%u minheap=%u rssi=%d", (unsigned) nt_rx.sek, (unsigned) pub, (unsigned) pkt,
           (unsigned) esp_get_free_heap_size(), (unsigned) esp_get_minimum_free_heap_size(), rssi);
}
