// Checker for the DMX receive tests (test firmware 4): every complete frame is checked in the interrupt.
// Pattern of the test sender (dmx_test_tx.h): slot 1 = running number, slot 2 = 255 - number,
// slot i (from 3) = (number * 31 + i * 7) & 255. The number increases by 1 with every frame.
#pragma once
#include <cstdint>
#include "esphome/core/hal.h"

struct DmxPruef {
  volatile uint32_t rahmen = 0;        // all frames with start code 0
  volatile uint32_t schlecht = 0;      // pattern does not match
  volatile uint32_t luecken = 0;       // number jumps
  volatile uint32_t verloren = 0;      // sum of the skipped numbers
  volatile uint32_t doppelt = 0;       // same number twice
  volatile uint32_t kurz = 0;          // fewer than 3 slots
  volatile uint32_t je_laenge[5] = {0, 0, 0, 0, 0};   // 512, 200, 24, 13, other
  volatile uint16_t letzte_laenge = 0;
  volatile uint8_t letzte_nr = 0;
  volatile bool hat_nr = false;
  // first mismatch found
  volatile uint16_t f_laenge = 0, f_stelle = 0;
  volatile uint8_t f_soll = 0, f_ist = 0, f_nr = 0;
};

static DmxPruef dmx_pruef;

// runs in the component's interrupt (IRAM): touch RAM only, no library calls
static void IRAM_ATTR dmx_pruefe_rahmen(const uint8_t *s, uint16_t n, void *) {
  DmxPruef &p = dmx_pruef;
  p.rahmen = p.rahmen + 1;
  p.letzte_laenge = n;
  const int k = n == 512 ? 0 : n == 200 ? 1 : n == 24 ? 2 : n == 13 ? 3 : 4;
  p.je_laenge[k] = p.je_laenge[k] + 1;
  if (n < 3) {
    p.kurz = p.kurz + 1;
    return;
  }
  const uint8_t nr = s[0];
  uint16_t stelle = 0;
  uint8_t soll = 0, ist = 0;
  if (s[1] != (uint8_t) (255 - nr)) {
    stelle = 2; soll = (uint8_t) (255 - nr); ist = s[1];
  } else {
    for (uint16_t i = 3; i <= n; i++) {
      const uint8_t w = (uint8_t) (nr * 31 + i * 7);
      if (s[i - 1] != w) { stelle = i; soll = w; ist = s[i - 1]; break; }
    }
  }
  if (stelle != 0) {
    if (p.schlecht == 0) { p.f_laenge = n; p.f_stelle = stelle; p.f_soll = soll; p.f_ist = ist; p.f_nr = nr; }
    p.schlecht = p.schlecht + 1;
    p.hat_nr = false;
    return;
  }
  if (p.hat_nr) {
    const uint8_t d = (uint8_t) (nr - p.letzte_nr);
    if (d == 0) p.doppelt = p.doppelt + 1;
    else if (d != 1) { p.luecken = p.luecken + 1; p.verloren = p.verloren + (uint8_t) (d - 1); }
  }
  p.letzte_nr = nr;
  p.hat_nr = true;
}
