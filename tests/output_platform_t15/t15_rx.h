// T15 Empfaenger (Kern-Komponente dmx, mode rx): feste Sensoren Kanal 30..53.
//  - jede veroeffentlichte Probe (on_raw_value, vor allen Filtern) ruft t15_raw(); Kanal 30 gilt als Rahmenticker (jeder Rahmen mit >= 30 Kanaelen)
//  - Aenderungen je Kanal werden gesammelt und alle <= 100 ms als eine Zeile ausgegeben:   T15RXC t=<ms> <kanal>=<wert> <kanal>=<wert> ...
//  - bei jedem Wechsel des Markers (Kanal 52) steht sofort ein Abbild des ganzen Rahmens (aus dem Empfangspuffer, derselbe Rahmen wie der Marker):
//      T15SNAP t=<ms> m=<Marker> p=<Phase> V=<Kanal 30..51 Komma>
//  - je Sekunde:  T15RX: sek=<n> fps=<Rahmen/s> maxgap=<ms> gaps50=<Luecken > 50 ms> ph=<Phase> m=<Marker> nebel=<Summe Kanal 1..13 im Empfang> rahmen=<gesamt>
// Die Schleifenabstaende (LOOP:-Zeilen) liefert nt_loop_probe() aus dmx_nachtest.h.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include "dmx_nachtest.h"

struct T15Rx {
  int last[64];
  bool init = false;
  std::string buf;
  uint32_t buf_start = 0;
  uint32_t frames = 0, frames_vor = 0, sek = 0;
  uint32_t last_frame_ms = 0, maxgap = 0, gaps50 = 0;
  int marker = -1;
  int phase = -1;
  uint32_t nebel_summe_max = 0;
};
static T15Rx t15rx;

static inline void t15_rx_init() {
  if (!t15rx.init) {
    for (int i = 0; i < 64; i++) t15rx.last[i] = -1;
    t15rx.init = true;
  }
}

static inline void t15_rx_flush(bool erzwingen = false) {
  t15_rx_init();
  T15Rx &r = t15rx;
  if (r.buf.empty()) return;
  const uint32_t now = esphome::millis();
  if (!erzwingen && now - r.buf_start < 100 && r.buf.size() < 280) return;
  ESP_LOGI("dmxtest", "T15RXC t=%u%s", (unsigned) r.buf_start, r.buf.c_str());
  r.buf.clear();
}

static inline void t15_raw(esphome::dmx::DMXComponent *d, int ch, float x) {
  t15_rx_init();
  T15Rx &r = t15rx;
  if (ch < 0 || ch > 63) return;
  const uint32_t now = esphome::millis();
  const int v = std::isfinite(x) ? (int) x : -1;
  if (ch == 30) {
    if (r.last_frame_ms != 0) {
      const uint32_t gap = now - r.last_frame_ms;
      if (gap > r.maxgap) r.maxgap = gap;
      if (gap > 50) r.gaps50++;
    }
    r.last_frame_ms = now;
    r.frames++;
  }
  if (r.last[ch] != v) {
    r.last[ch] = v;
    if (r.buf.empty()) r.buf_start = now;
    char t[16];
    snprintf(t, sizeof(t), " %d=%d", ch, v);
    r.buf += t;
    if (r.buf.size() >= 280) t15_rx_flush(true);
  }
  if (ch == 53) r.phase = v;
  if (ch == 52 && v != r.marker) {
    r.marker = v;
    t15_rx_flush(true);
    char l[22 * 5 + 4];
    int p = 0;
    for (int c = 30; c <= 51; c++) p += snprintf(l + p, sizeof(l) - p, "%s%u", c > 30 ? "," : "", (unsigned) d->get_rx_channel(c));
    ESP_LOGI("dmxtest", "T15SNAP t=%u m=%d p=%u V=%s", (unsigned) now, v, (unsigned) d->get_rx_channel(53), l);
  }
}

// einmal je Sekunde aus interval
static inline void t15_rx_sekunde(esphome::dmx::DMXComponent *d) {
  t15_rx_init();
  T15Rx &r = t15rx;
  t15_rx_flush(true);
  unsigned nebel = 0;
  for (uint16_t c = 1; c <= 13; c++) nebel += d->get_rx_channel(c);
  if (nebel > r.nebel_summe_max) r.nebel_summe_max = nebel;
  r.sek++;
  const uint32_t fps = r.frames - r.frames_vor;
  r.frames_vor = r.frames;
  ESP_LOGI("dmxtest", "T15RX: sek=%u fps=%u maxgap=%u gaps50=%u ph=%d m=%d nebel=%u rahmen=%u", (unsigned) r.sek, (unsigned) fps, (unsigned) r.maxgap,
           (unsigned) r.gaps50, r.phase, r.marker, nebel, (unsigned) r.frames);
  r.maxgap = 0;
  r.gaps50 = 0;
}
