// Hilfsfunktionen des Nachtests 2026-11-30 (Antrag #23521, Komponente `dmx` UNVERAENDERT).
//
// nt_loop_probe():  wird aus on_loop jeden Durchlauf des Hauptprogramms einmal gerufen und misst den Abstand zwischen zwei
//                   Aufrufen (= Dauer eines ganzen Durchlaufs einschliesslich aller Komponenten und der Ruhepause).
//                   Einmal je Sekunde eine Zeile "[dmxtest] LOOP: ...". ESPHome selbst warnt erst ab 50 ms.
// nt_nebelwache():  prueft, dass die DMX-Kanaele 1 bis 13 (gesperrter Bereich, Startadresse 1) im Sendepuffer 0 sind.
//                   Sonst wird eine Fehlerzeile geschrieben UND der Puffer dort auf 0 gesetzt.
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
  uint32_t n = 0;              // Abstaende im Fenster (1 s)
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

// Gesperrter Bereich: Kanaele 1-13 muessen im Sendepuffer 0 bleiben. Aufruf alle 1 s; Ausgabe "ok" nur alle 5 Pruefungen.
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


// ---------------------------------------------------------------- Empfaengerseite (T3 / T5 / T6), neu am 30.11. fuer den neuen Kopf 95ed3eb7
// Der Sender (nt3tx) schreibt auf Kanal 32 einen Zaehler, der sich in jedem Durchlauf aendert; wechselt er zwischen zwei Durchlaeufen des
// Empfaengers, ist ein neuer Rahmen angekommen (die Komponente holt je Durchlauf hoechstens ein Paket). Das zaehlt in BEIDEN Staenden
// Rahmen, auch wenn dort gleiche Werte nicht veroeffentlicht werden.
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

// jede veroeffentlichte Probe (on_raw_value, vor den Filtern)
static inline void nt_pub_zaehlen(int tag, float) {
  if (tag >= 0 && tag < 16) nt_rx.pub[tag]++;
}

// Ausgabe nur bei geaendertem Wert nach den Filtern (T3/T5): Tag 0 = A30, 1 = B30, 2 = D31
static inline void nt_sensor_wert(int tag, float x) {
  static const char *n[3] = {"A30", "B30", "D31"};
  if (tag < 0 || tag > 2) return;
  const float l = nt_rx.letzter_wert[tag];
  if (std::isnan(l) || l != x) {
    ESP_LOGI("dmxtest", "SENSOR %s: %.1f", n[tag], x);
    nt_rx.letzter_wert[tag] = x;
  }
}

// T3/T5: einmal je Sekunde, SUMMEN seit dem Start
static inline void nt_sekundenbericht() {
  ESP_LOGI("dmxtest", "PUB: A30=%u B30=%u D31=%u PKT=%u", (unsigned) nt_rx.pub[0], (unsigned) nt_rx.pub[1], (unsigned) nt_rx.pub[2],
           (unsigned) nt_rx.pkt);
}

// T6: einmal je Sekunde, Werte JE SEKUNDE (pub = Summe aller Sensoren)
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
