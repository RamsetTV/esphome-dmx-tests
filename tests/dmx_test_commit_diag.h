// Checker for the `dmx` component from ESPHome PR #22528 (test firmware 6), version 2 with DIAGNOSTICS (compares the leading part from the new frame with the reported packet size).
// This component offers no per-frame access; the main loop checks, on every pass, the most recently
// read state (a sample). Pattern of the test sender: slot 1 = running number, slot 2 = 255 - number,
// slot i (from 3) = (number * 31 + i * 7) & 255.  From this one can calculate back, for EVERY slot from 3 on, which
// frame (which number) its value comes from: nr_i = ((value - 7 * i) * 223) & 255   (223 is the inverse of 31 mod 256).
// A clean frame shows the same number throughout; past the end of a short frame this component still holds
// old values (other numbers, but in contiguous runs). A corrupted byte shows up as a single outlier.
#pragma once
#include "esphome/components/dmx/dmx.h"
#include <cstdint>

struct DmxCommitPruef {
  uint32_t proben = 0;          // passes with a new frame number in slot 1
  uint32_t start = 0;           // samples before the first frame (all 0) - not counted
  uint32_t kopf_falsch = 0;     // slot 2 does not match slot 1
  uint32_t ganz512 = 0;         // all 512 slots from the same frame
  uint32_t genau[3] = {0, 0, 0};// leading part from the new frame is exactly 200 / 24 / 13 slots long
  uint32_t gemischt = 0;        // leading part from the new frame has a different length: mix of two frames
  uint32_t gemischt_vorgaenger = 0;   // ... and the rest comes exactly from the frame before it (number - 1)
  uint32_t ausreisser = 0;      // samples with single slots that match no neighbor (corrupted bytes)
  uint32_t max_abschnitte = 0;  // largest number of contiguous sections in one sample
  uint32_t spruenge = 0, uebersprungen = 0;   // frame number rose by more than 1: frames in between not seen
  int letzte_nr = -1;
  uint16_t a_kanal = 0; uint8_t a_wert = 0, a_nr = 0;   // first outlier
  uint16_t g_laenge = 0; uint8_t g_nr = 0, g_rest_nr = 0;   // first mix
  uint32_t anfang_gleich = 0, anfang_kleiner = 0, anfang_groesser = 0;   // leading part (slots) versus packet.size - 1
};

static DmxCommitPruef dmx_commit;

static inline void dmx_commit_probe(esphome::dmx::DMXComponent *d) {
  DmxCommitPruef &p = dmx_commit;
  const uint8_t nr = d->get_rx_channel(1);
  const uint8_t k2 = d->get_rx_channel(2);
  if ((int) nr == p.letzte_nr) return;                 // no new frame since the last sample
  if (nr == 0 && k2 == 0 && p.proben == 0) { p.start++; return; }
  p.proben++;
  if (p.letzte_nr >= 0) {
    const uint8_t dnr = (uint8_t) (nr - (uint8_t) p.letzte_nr);
    if (dnr != 1) { p.spruenge++; p.uebersprungen += (uint8_t) (dnr - 1); }
  }
  p.letzte_nr = nr;
  if (k2 != (uint8_t) (255 - nr)) { p.kopf_falsch++; return; }
  // sections of the same origin across slots 3..512
  uint16_t anfang = 2;            // length of the leading part that comes from the new frame
  bool im_anfang = true;
  uint8_t lauf_nr = nr, rest_nr = nr;
  uint16_t lauf_len = 2;          // slots 1 and 2 belong to the new frame
  uint32_t abschnitte = 1;
  bool ausreisser = false;
  for (uint16_t i = 3; i <= 512; i++) {
    const uint8_t v = d->get_rx_channel(i);
    const uint8_t q = (uint8_t) ((uint8_t) (v - (uint8_t) (7 * i)) * 223);
    if (q == lauf_nr) {
      lauf_len++;
    } else {
      if (!im_anfang && lauf_len < 3 && !ausreisser) {  // very short section in the middle = corrupted bytes
        ausreisser = true;
        if (p.ausreisser == 0) { p.a_kanal = i - 1; p.a_wert = d->get_rx_channel(i - 1); p.a_nr = nr; }
      }
      if (im_anfang) { anfang = lauf_len; im_anfang = false; rest_nr = q; }
      lauf_nr = q; lauf_len = 1; abschnitte++;
    }
  }
  if (im_anfang) anfang = lauf_len;                    // all 512 from one frame
  {
    const uint32_t gemeldet = dmx_commit_diag.letzte_groesse > 0 ? dmx_commit_diag.letzte_groesse - 1 : 0;
    if (anfang == gemeldet) p.anfang_gleich++; else if (anfang < gemeldet) p.anfang_kleiner++; else p.anfang_groesser++;
  }
  if (abschnitte > p.max_abschnitte) p.max_abschnitte = abschnitte;
  if (ausreisser) p.ausreisser++;
  if (anfang >= 512) p.ganz512++;
  else if (anfang == 200) p.genau[0]++;
  else if (anfang == 24) p.genau[1]++;
  else if (anfang == 13) p.genau[2]++;
  else {
    if (p.gemischt == 0) { p.g_laenge = anfang; p.g_nr = nr; p.g_rest_nr = rest_nr; }
    p.gemischt++;
    if (rest_nr == (uint8_t) (nr - 1)) p.gemischt_vorgaenger++;
  }
}
