// T15 Sender: deterministischer Schrittablauf auf den Ausgaengen (Kanal 30..42) und den Lichtern / dem Luefter (Kanal 43..51),
// Marker auf Kanal 52 (Schrittzaehler) und 53 (Phase). Alles beschreibt NUR Kanaele ab 30.
// Gleiche Datei fuer die Plattform dmx (nt15tx.yaml) und fuer andyboeh/dmx512 (nt15tx_dmx512.yaml): ohne Licht / Luefter (USE_LIGHT / USE_FAN
// nicht definiert) entfallen die Fade-Schritte.
//
// Zeile je Schritt (eine Zeile, parsebar):  T15STEP n=<global> c=<Zyklus> s=<Index im Zyklus> ph=<Phase> m=<Marker> w=<Name> L=<13 Pegel, Komma>
// Phasen (Kanal 53):  1 liste | 2 sweep | 3 zufall | 4 fade_auf (Rampe laeuft) | 5 hold_voll | 6 fade_ab (Rampe laeuft) | 7 hold_aus
// Marker (Kanal 52) = (n % 100) + 1.  Der Pegel steht in L VOR der FloatOutput-Abbildung (min_power / max_power / inverted).
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esphome/components/output/float_output.h"
#ifdef USE_LIGHT
#include "esphome/components/light/light_state.h"
#include "esphome/components/light/light_call.h"
#endif
#ifdef USE_FAN
#include "esphome/components/fan/fan.h"
#endif

static const int T15_N = 13;   // Ausgaenge Kanal 30..42 (Nachbildung der 13 Kanaele der Nebelmaschine)

struct T15Ctx {
  esphome::output::FloatOutput *out[T15_N] = {nullptr};
  esphome::output::FloatOutput *mark_step = nullptr;    // Kanal 52
  esphome::output::FloatOutput *mark_phase = nullptr;   // Kanal 53
  float mark_off = 0.0f;                                // Plattform dmx: 0 (lround); dmx512: 0.3 (Abschneiden >> 8)
#ifdef USE_LIGHT
  esphome::light::LightState *l_mono = nullptr, *l_rgb = nullptr, *l_cwww = nullptr, *l_ct = nullptr;
#endif
#ifdef USE_FAN
  esphome::fan::Fan *fan = nullptr;
#endif
  bool ready = false;
  uint32_t due = 0;
  uint32_t n = 0, cycle = 0;
  int idx = 0;
  uint32_t lcg = 12345u;
  float lvl[T15_N] = {0};
};

static const float T15_LISTE[] = {0.0f, 0.001f, 0.002f, 1.0f / 255.0f, 0.004f, 0.01f, 0.1f, 0.25f, 0.498f, 0.5f,
                                  0.502f, 0.75f, 0.9f, 0.98f, 0.992f, 0.996f, 0.998f, 0.999f, 1.0f, 0.0f};
static const int T15_NLISTE = 20;
static const int T15_NSWEEP = 256;
static const int T15_NZUFALL = 20;
static const int T15_ZYKLUS_OHNE_LICHT = T15_NLISTE + T15_NSWEEP + T15_NZUFALL;   // 296

static inline float t15_zufall(T15Ctx &x) {
  x.lcg = x.lcg * 1664525u + 1013904223u;
  const uint32_t r = x.lcg >> 16;                  // 0..65535
  if ((r & 0xF) == 0) return 0.0f;                 // gut 6 %: exakt 0
  if ((r & 0xF) == 1) return 1.0f;                 // gut 6 %: exakt 1
  return (float) (r >> 4) / 4095.0f;
}

static inline void t15_marker(T15Ctx &x, int ph) {
  const int m = (int) (x.n % 100) + 1;
  x.mark_step->set_level(((float) m + x.mark_off) / 255.0f);
  x.mark_phase->set_level(((float) ph + x.mark_off) / 255.0f);
}

static inline void t15_log(T15Ctx &x, int ph, const char *was) {
  char l[T15_N * 14 + 8];
  int p = 0;
  for (int i = 0; i < T15_N; i++) p += snprintf(l + p, sizeof(l) - p, "%s%.9g", i ? "," : "", (double) x.lvl[i]);
  ESP_LOGI("dmxtest", "T15STEP n=%u c=%u s=%d ph=%d m=%d w=%s L=%s", (unsigned) x.n, (unsigned) x.cycle, x.idx, ph, (int) (x.n % 100) + 1, was, l);
}

static inline void t15_setze_alle(T15Ctx &x, float level) {
  for (int i = 0; i < T15_N; i++) {
    x.lvl[i] = level;
    x.out[i]->set_level(level);
  }
}

// Aufruf alle ~10 ms aus interval. Gibt nichts zurueck.
static inline void t15_tick(T15Ctx &x) {
  const uint32_t now = esphome::millis();
  if (!x.ready) {
    x.ready = true;
    x.due = now + 5000;          // Hub und Empfaenger zur Ruhe kommen lassen
    return;
  }
  if ((int32_t) (now - x.due) < 0) return;
  const int i = x.idx;
  int ph = 0;
  uint32_t hold = 300;
  const char *was = "";
  if (i < T15_NLISTE) {
    ph = 1; was = "liste"; hold = 300;
    t15_setze_alle(x, T15_LISTE[i]);
  } else if (i < T15_NLISTE + T15_NSWEEP) {
    ph = 2; was = "sweep"; hold = 120;
    const int k = i - T15_NLISTE;
    t15_setze_alle(x, (float) k / 255.0f);
  } else if (i < T15_ZYKLUS_OHNE_LICHT) {
    ph = 3; was = "zufall"; hold = 300;
    for (int c = 0; c < T15_N; c++) {
      x.lvl[c] = t15_zufall(x);
      x.out[c]->set_level(x.lvl[c]);
    }
  }
#if defined(USE_LIGHT) && defined(USE_FAN)
  else if (i == T15_ZYKLUS_OHNE_LICHT + 0) {
    ph = 4; was = "fade_auf"; hold = 3000;
    { auto c = x.l_mono->make_call(); c.set_state(true); c.set_brightness(1.0f); c.set_transition_length(5000); c.perform(); }
    { auto c = x.l_rgb->make_call(); c.set_state(true); c.set_brightness(1.0f); c.set_rgb(1.0f, 1.0f, 1.0f); c.set_transition_length(5000); c.perform(); }
    { auto c = x.l_cwww->make_call(); c.set_state(true); c.set_brightness(1.0f); c.set_color_temperature(250.0f); c.set_transition_length(5000); c.perform(); }
    { auto c = x.l_ct->make_call(); c.set_state(true); c.set_brightness(1.0f); c.set_color_temperature(250.0f); c.set_transition_length(5000); c.perform(); }
    { auto c = x.fan->make_call(); c.set_state(true); c.set_speed(40); c.perform(); }
  } else if (i == T15_ZYKLUS_OHNE_LICHT + 1) {
    ph = 4; was = "fan_100"; hold = 3500;
    { auto c = x.fan->make_call(); c.set_state(true); c.set_speed(100); c.perform(); }
  } else if (i == T15_ZYKLUS_OHNE_LICHT + 2) {
    ph = 5; was = "hold_voll"; hold = 1500;
  } else if (i == T15_ZYKLUS_OHNE_LICHT + 3) {
    ph = 6; was = "fade_ab"; hold = 6500;
    { auto c = x.l_mono->make_call(); c.set_state(false); c.set_transition_length(5000); c.perform(); }
    { auto c = x.l_rgb->make_call(); c.set_state(false); c.set_transition_length(5000); c.perform(); }
    { auto c = x.l_cwww->make_call(); c.set_state(false); c.set_transition_length(5000); c.perform(); }
    { auto c = x.l_ct->make_call(); c.set_state(false); c.set_transition_length(5000); c.perform(); }
    { auto c = x.fan->make_call(); c.set_state(false); c.perform(); }
  } else if (i == T15_ZYKLUS_OHNE_LICHT + 4) {
    ph = 7; was = "hold_aus"; hold = 1000;
  }
#endif
  else {
    // Zyklusende (ohne Licht: nach dem letzten Zufallsschritt) -> neuer Zyklus
    x.idx = 0;
    x.cycle++;
    x.due = now;
    return;
  }
  t15_marker(x, ph);
  t15_log(x, ph, was);
  x.n++;
  x.idx++;
  x.due = now + hold;
}
