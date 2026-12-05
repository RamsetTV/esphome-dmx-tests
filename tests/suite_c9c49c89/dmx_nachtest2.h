// Zusatz fuer T7 / T8 (30.11., neuer Kopf 95ed3eb7): eigener Sender mit fester Rahmenlaenge und Pausen, Empfaengerzaehler je Sensor.
// Die Komponente `dmx` (mode tx, OHNE Licht / Zahl) installiert nur den Treiber; gesendet wird hier direkt mit der Bibliothek esp_dmx.
// GESPERRTER BEREICH: der eigene Puffer schreibt NIE auf Kanal 1-13: vor jedem Schreiben werden sie auf 0 gesetzt, einmal je Sekunde wird geprueft.
#pragma once
#include "dmx_nachtest.h"
#include <cstring>

struct NtEigen {
  uint8_t buf[513];
  uint32_t letzter_ms = 0, gesendet = 0, gesendet_vor = 0, fehler = 0, zaehler = 0, sek = 0;
  bool pause = false;
  bool init = false;
  uint32_t wache_n = 0, wache_bad = 0;
};
static NtEigen nt_eig;

static inline void nt_eigen_init() {
  if (!nt_eig.init) {
    memset(nt_eig.buf, 0, sizeof(nt_eig.buf));
    nt_eig.init = true;
  }
}

// nslots = Zahl der Kanaele (ohne Startcode); gesendet werden nslots + 1 Bytes. Aufruf aus on_loop.
static inline void nt_eigen_loop(int port, int nslots, uint32_t periode_ms) {
  nt_eigen_init();
  if (nt_eig.pause) return;
  const uint32_t jetzt = esphome::millis();
  if (jetzt - nt_eig.letzter_ms < periode_ms) return;
  if (!dmx_wait_sent((dmx_port_t) port, 0)) return;
  memset(nt_eig.buf + 1, 0, 13);   // Kanal 1-13 (gesperrter Bereich) immer 0
  nt_eig.buf[0] = 0;
  const size_t n = (size_t) nslots + 1;
  dmx_write((dmx_port_t) port, nt_eig.buf, n);
  const size_t s = dmx_send_num((dmx_port_t) port, n);
  if (s == n) {
    nt_eig.gesendet++;
  } else {
    nt_eig.fehler++;
  }
  nt_eig.letzter_ms = jetzt;
}

static inline void nt_eigen_wache_bericht(int nslots) {
  nt_eigen_init();
  unsigned summe = 0;
  for (int c = 1; c <= 13; c++) summe += nt_eig.buf[c];
  nt_eig.wache_n++;
  if (summe != 0) {
    memset(nt_eig.buf + 1, 0, 13);
    nt_eig.wache_bad++;
    ESP_LOGE("dmxtest", "NEBELWACHE VERLETZT: Kanaele 1-13 waren nicht 0 (Summe %u) - auf 0 gesetzt (Verletzungen %u)", summe, (unsigned) nt_eig.wache_bad);
  } else if (nt_eig.wache_n % 5 == 1) {
    ESP_LOGI("dmxtest", "NEBELWACHE: ok, Kanaele 1-13 sind 0 (%u Pruefungen, Verletzungen %u)", (unsigned) nt_eig.wache_n, (unsigned) nt_eig.wache_bad);
  }
  nt_eig.sek++;
  ESP_LOGI("dmxtest", "TX: sek=%u gesendet=%u fehler=%u pause=%d slots=%d", (unsigned) nt_eig.sek, (unsigned) (nt_eig.gesendet - nt_eig.gesendet_vor),
           (unsigned) nt_eig.fehler, nt_eig.pause ? 1 : 0, nslots);
  nt_eig.gesendet_vor = nt_eig.gesendet;
}

// ---------------- Empfaengerseite T7 / T8: je Sensor Proben je Sekunde, letzter Wert, falsche Werte
struct NtSens {
  uint32_t pub[4] = {0, 0, 0, 0}, pub_vor[4] = {0, 0, 0, 0}, falsch[4] = {0, 0, 0, 0};
  float letzt[4] = {-1, -1, -1, -1};
  uint8_t k22 = 0;
  bool k22_gesehen = false;
  uint32_t frames = 0, frames_vor = 0, sek = 0;
};
static NtSens nt_s;

static inline void nt_sens_pub(int tag, float x, float soll) {
  if (tag < 0 || tag > 3) return;
  nt_s.pub[tag]++;
  nt_s.letzt[tag] = x;
  if (soll >= 0 && x != soll) nt_s.falsch[tag]++;
}

// Rahmenzaehler: ein Kanal, den der Sender in jedem Rahmen aendert; Aufruf aus on_loop des Empfaengers
static inline void nt_frame_probe(esphome::dmx::DMXComponent *d, uint16_t kanal) {
  const uint8_t v = d->get_rx_channel(kanal);
  if (nt_s.k22_gesehen && v != nt_s.k22) nt_s.frames++;
  nt_s.k22 = v;
  nt_s.k22_gesehen = true;
}

static inline void nt_sens_bericht(const char *kopf) {
  nt_s.sek++;
  uint32_t d[4];
  for (int i = 0; i < 4; i++) {
    d[i] = nt_s.pub[i] - nt_s.pub_vor[i];
    nt_s.pub_vor[i] = nt_s.pub[i];
  }
  const uint32_t fr = nt_s.frames - nt_s.frames_vor;
  nt_s.frames_vor = nt_s.frames;
  ESP_LOGI("dmxtest", "%s: sek=%u p0=%u p1=%u p2=%u p3=%u falsch=%u,%u,%u,%u v=%.0f,%.0f,%.0f,%.0f fr=%u", kopf, (unsigned) nt_s.sek, (unsigned) d[0],
           (unsigned) d[1], (unsigned) d[2], (unsigned) d[3], (unsigned) nt_s.falsch[0], (unsigned) nt_s.falsch[1], (unsigned) nt_s.falsch[2],
           (unsigned) nt_s.falsch[3], nt_s.letzt[0], nt_s.letzt[1], nt_s.letzt[2], nt_s.letzt[3], (unsigned) fr);
}
