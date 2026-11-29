// Test sender for the DMX receive tests (test firmware 5). Sends a checkable pattern in alternating modes.
// Pattern: slot 1 = running number, slot 2 = 255 - number, slot i (from 3) = (number * 31 + i * 7) & 255.
// WARNING: writes ALL slots, including slot 1. Never run it with real DMX fixtures on the line - only with the receiver board.
#pragma once
#include "esphome/components/uart/uart.h"
#include "esphome/core/hal.h"
#include <driver/uart.h>

struct DmxTestTx {
  uint8_t buf[513];
  uint8_t nr = 0;
  uint32_t rahmen = 0;
};

static DmxTestTx dmx_tx;

// one frame with n slots; first waits until the previous one is completely sent, then sets the BREAK immediately
static inline void dmx_tx_rahmen(esphome::uart::UARTComponent *u, uint16_t n) {
  dmx_tx.nr++;
  uint8_t *b = dmx_tx.buf;
  b[0] = 0;
  b[1] = dmx_tx.nr;
  b[2] = (uint8_t) (255 - dmx_tx.nr);
  for (uint16_t i = 3; i <= n; i++) b[i] = (uint8_t) (dmx_tx.nr * 31 + i * 7);
  u->flush();
  uart_set_line_inverse(UART_NUM_1, UART_SIGNAL_TXD_INV);          // BREAK
  esphome::delayMicroseconds(100);
  uart_set_line_inverse(UART_NUM_1, UART_SIGNAL_INV_DISABLE);      // MARK AFTER BREAK
  esphome::delayMicroseconds(12);
  u->write_array(b, n + 1);
  dmx_tx.rahmen++;
}

// Modes in rotation, 15 s each:
//   0: 512 slots, back to back (no pause)      1: 512 slots with a 3 ms pause
//   2: 24 slots, back to back (shortest allowed spacing, about 800 frames/s)
//   3: 200 slots, back to back                 4: 13 slots with a 30 ms pause (like a small controller)
static inline void dmx_tx_schritt(esphome::uart::UARTComponent *u) {
  static const struct { uint16_t n; uint8_t stoss; uint16_t pause_ms; } ART[5] = {
      {512, 4, 0}, {512, 1, 3}, {24, 60, 0}, {200, 8, 0}, {13, 1, 30}};
  static uint32_t naechster = 0;
  const uint32_t jetzt = esphome::millis();
  if ((int32_t) (jetzt - naechster) < 0) return;
  const uint8_t art = (jetzt / 15000) % 5;
  for (uint8_t k = 0; k < ART[art].stoss; k++) dmx_tx_rahmen(u, ART[art].n);
  naechster = esphome::millis() + ART[art].pause_ms;
}
