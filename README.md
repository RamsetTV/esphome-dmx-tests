# Test report for ESPHome pull request #22528 (DMX send and receive)

This report describes the status on 2026-11-28. Pull request: <https://github.com/esphome/esphome/pull/22528>

All numbers come from the logs in [`logs/`](logs/). The firmware that produced each log is listed in [`tests/README.md`](tests/README.md).

## 1. Summary

- I tested the component from the pull request on real hardware. The hardware consisted of two boards, each with an ESP32 and an isolated RS-485 transceiver. The boards were connected with a DMX cable.
- **Sending:** No errors occurred. 9,344 frames of 512 slots were checked individually, and none of them was faulty. For the light and number platforms, 146 of 146 comparisons were exact.
- **Receiving from a steady sender** (always 512 slots, about 29 frames/s): No errors occurred. All packets were complete and correct.
- **Receiving from a sender that changes the frame length during operation:** In this case, the reported packet size is often smaller than the frame that was transmitted on the cable. The slots after the reported size keep their old values. This is the only problem that was found.
- In all runs, there was no crash, no restart, no error code and no warning from the component.

## 2. Setup

| Item | Value |
|---|---|
| Boards | two identical boards of my own design (IR-RF-Controller V1.1), each with an ESP32 DevKit that is plugged into the board (see [esp32-boards](https://github.com/RamsetTV/esp32-boards)) |
| Chip | classic ESP32; chip data read from one of the two modules: ESP32-D0WD-V3, revision 3.1, 4 MB flash |
| RS-485 | isolated transceiver ISO3082, DE and /RE connected together to GPIO4, receive on GPIO16, transmit on GPIO17, UART 1 |
| Connection | one DMX cable (1 m) between the two boards; the line is terminated at both ends with 120 Ω between the data lines; the termination is enabled on each board with jumper JP1 (resistor R18) |
| Software | ESPHome 2026.11.1, ESP-IDF 5.5.6 |
| Additional load | WiFi, API and web server were active in all runs with the component; the Bluetooth proxy was active in the receive runs (except in the run "no Bluetooth") |

### Version of the component under test

- The tested version is a local copy of the pull request (diff of 2026-11-28, pull request last changed on 2026-11-27).
- ESPHome 2026.11.1 does not provide `cg.slot_list` / `SlotList` yet. For this reason, only the places in `__init__.py` and `dmx.h` that use them were replaced by plain functions and `std::vector`. `dmx.cpp` was not changed.
- **The pull request was not tested on the development branch (`dev`) of ESPHome.**
- **Later commits are not covered.** After I made my copy, the pull request received further commits on 2026-11-28 (head `56bb2f3f`). Apart from the adaptation described above, my copy differs from that head only in `send_universe_()` in `dmx.cpp`. The head adds log output there and calls `dmx_wait_sent` with 30 ms instead of 1 tick. The receive code and the light, number and sensor platforms are identical. My send tests therefore ran with a wait time of 1 tick.
- For the diagnostic runs, counters were added to `dmx.cpp` / `dmx.h` (packet sizes, error codes, loop interval). For one run, the wait time in `dmx_receive` was also changed from 1 to 30 ticks. Both changes are included as patches in [`pr22528_local_changes/`](pr22528_local_changes/).

## 3. Method

**Test pattern.** Every frame contains a sequence number: slot 1 = number, slot 2 = 255 − number, slot i (from 3) = (number · 31 + i · 7) mod 256. It is therefore possible to calculate from every slot value which frame it came from. A frame that contains values of two different frames is detected immediately.

**Stress sender** (my own test firmware, UART at 250 kbaud 8N2, BREAK 100 µs, MAB 12 µs). The sender uses five modes in sequence. Each mode lasts 15 s:

- 512 slots, without a pause between the frames
- 512 slots with a 3 ms pause
- 24 slots, without a pause between the frames (about 680 frames/s measured at the receiver)
- 200 slots, without a pause between the frames
- 13 slots with a 30 ms pause

This sender is an intentionally extreme test case. A lighting console normally does not change the frame length during operation.

**Steady sender.** This sender always sends 512 slots with a 3 ms pause, at about 29 frames/s.

**Checking the reception of the pull request's component.** The component does not provide access to individual frames. The check was therefore done with samples in the main loop. After every new packet, all 512 slots were read and evaluated.

**Checking with my component.** The interrupt handler checks every single frame against the pattern. Gaps in the frame number are counted.

## 4. Results: component of the pull request

### 4.1 Sending (`mode: tx`)

| Test | Duration | Result |
|---|---|---|
| Pattern written with `set_slots(1, buf, 512)`; a new pattern every 100 ms; the receiver checks every frame | about 5 min | 9,344 frames of 512 slots, **0 faulty**, no pattern number skipped, 30.3 to 31.0 frames/s, no warning |
| Light platform (dimmer, rgb, rgbw) and number platform; a new set of values every 4 s; 5 sets of values | 150 s | 37 steps, **146 of 146** reports of the receiver were equal to the expected values, 512 slots, 30.9 frames/s, no warning |

- No frame contained values of two patterns. This was also true at the moments when the pattern changed.
- In all 9,346 cases, the pause between the frames was long enough for the receiver to recognise the frame boundary unambiguously.
- The light test used `gamma_correct: 1.0` and a transition of 0 s. The values are rounded correctly (half brightness gives 128; 0.2 gives 51; 0.8 gives 204).
- In both send tests, `rdm` had the default value of the pull request.

### 4.2 Receiving from the steady sender (`mode: rx`, `rdm: false`)

| Setting | Duration | Calls of `dmx_receive` | Packets | Packet size | Samples |
|---|---|---|---|---|---|
| as in the pull request (wait time 1 tick) | 240 s | 14,399 | 2,885 | all 513 | 2,885, **all complete**, 0 mixed |
| wait time 30 ticks | 240 s | 7,225 | 7,223 | all 513 | 7,222, **all complete**, 0 mixed |

- With the setting of the pull request, about 12 packets per second arrive in the main loop, while about 29 frames per second are sent. The values are still current.
- With a wait time of 30 ticks, every frame arrives. The mean interval of the main loop increases from 17.6 ms to 35.1 ms.

### 4.3 Receiving from the stress sender

**Samples in the main loop**

| Run | Duration | Samples | complete 512 / 200 / 24 / 13 | leading part new, rest older |
|---|---|---|---|---|
| `rdm: false` | 10 min | 25,304 | 179 / 864 / 2,143 / 7,773 | 14,343 (57 %) |
| `rdm: true` (default of the pull request) | 4 min | 10,348 | 300 / 313 / 1,430 / 2,893 | 5,412 (52 %) |

**Counters in the diagnostic copy (`rdm: false`, 4 min each)**

| Run | Packets | Size 513 | 201 | 25 | 14 | other size |
|---|---|---|---|---|---|---|
| wait time 1 tick, with Bluetooth | 10,288 | 80 | 360 | 534 | 3,408 | 5,906 |
| wait time 1 tick, no Bluetooth | 9,431 | 16 | 198 | 291 | 3,285 | 5,641 |
| wait time 30 ticks, with Bluetooth | 10,630 | 327 | 363 | 1,504 | 5,541 | 2,895 |

These values show the following:

- The error code of `dmx_receive` was "ok" in all cases.
- In 10,279 of 10,286 samples, the new leading part ended exactly at the reported packet size. The component therefore passes on correctly what the library reports. However, the reported size is often smaller than the frame that was transmitted on the cable.
- Results by sender mode (first diagnostic run): 13 slots with a pause: 1,024 of 1,024 complete; 24 slots without a pause between the frames: 21 %; 200 slots without a pause between the frames: 13 %; 512 slots: 2 %.
- Bluetooth is not the cause. The run without Bluetooth shows the same behaviour, with a loop interval of 17.5 ms instead of 18.0 ms.
- Run with 30 ticks: In the first time period after the start, the sender sent 512 slots, and all 327 packets had size 513. After the sender had used its shorter modes, size 513 did not occur again until the end of the run.

**What this means in practice.** With a sender that has a fixed frame length, none of these effects occurred. In practice, this would affect a user who changes from a sender with short frames to a sender with long frames during operation and does not restart the ESP.

**Assumption, not verified:** The library ends a packet as soon as the most recently observed packet size is reached. I did not check this in the source code of the library.

## 5. My own component `dmx512_rx` (receive only, ESP32 only)

**Design summary**

- The component uses its own UART interrupt handler and does not use the UART driver of the IDF. The handler is kept in RAM and runs at interrupt level 3.
- The frame boundary is the BREAK. A frame is delivered only if it is certain, at the time when the BREAK is handled, that no byte of the next frame had started to arrive. This is certain if the line was low and the receiver was idle. Both values come from one read of the status register.
- In addition, the frame must have the same length as the previous frame.
- If the boundary cannot be proven, the frame is discarded. The component does not guess.

**Results, every frame checked individually**

| Sender | Duration | Frames checked | faulty | boundary unproven | not delivered | overflows |
|---|---|---|---|---|---|---|
| stress sender, with additional forced flash writes every second | 5 min | 57,187 | **0** | 20 | 77 (0.13 %) | 0 |
| stress sender | 10 min | 105,320 | **0** | 28 | 117 (0.11 %) | 0 |
| steady sender | 3 min | 5,494 | **0** | 2 | 6 | 0 |
| component of the pull request as sender | about 5 min | 9,344 | **0** | 0 | 0 | 0 |

**Test history**

- The first version accepted 5 wrong frames in 5 minutes while flash writes were active.
- The second version (interrupt handler in RAM) accepted 1 wrong frame out of 211,798 in 20 minutes (the frame had 25 instead of 24 slots).
- Cause: The UART of the ESP32 reports the BREAK as an event and gives no position in the data stream. If the event is handled too late, bytes of the next frame are already in the FIFO. The boundary is then set at the wrong position.
- The third version solves this problem with the proof from the status register. In 162,719 BREAKs of the two long runs, the boundary could be proven 162,671 times.

**Earlier tests of the hardware**

- Loop test on one board (sending and receiving on the same chip): 14 of 14.
- Value test over the cable between two boards: 6 of 6 and 48 of 48.

**Limitation.** The proof from the status register is implemented and tested only for the classic ESP32. For the ESP32-S3 it is not yet implemented. (I plan a variant of my board in which the ESP32-S3 is soldered on and not plugged in.)

## 6. What was not tested

- The pull request on the development branch of ESPHome (I tested only the adapted copy on 2026.11.1).
- A commercial lighting console or commercial DMX fixtures as the device at the other end of the cable. In all runs, one of my own boards was at each end of the cable.
- RDM communication. Only the `rdm` option was tested, both switched on and switched off, while receiving DMX.
- The sensor platform as an entity in Home Assistant, and `channel_id`. The values were read through the programming interface of the component.
- For the lights: transitions, effects, gamma values other than 1.0, and control from Home Assistant. The values came from a program on the device.
- Chips other than the classic ESP32, and UARTs other than UART 1.
- Long-term runs. The runs lasted 2.5 to 20 minutes.

## 7. Disclosure

- The tested version is an adapted copy. See section 2.
- The receive component `dmx512_rx`, the test firmware, the check programs and the evaluation were created with AI assistance, to make the test procedure faster. The values are plausible to me, and I followed the log output while the tests were running. I therefore have no doubts about their correctness.
- The stress sender is an extreme test case and **not** a typical DMX signal. I used it because I wanted to be certain.

## 8. Contents of this repository

- [`components/dmx512_rx/`](components/dmx512_rx/) – my receive component
- [`tests/`](tests/) – all test configurations and check programs (senders, receivers, sample checker)
- [`pr22528_local_changes/`](pr22528_local_changes/) – the two diagnostic patches
- [`logs/`](logs/) – the logs of all runs named above

The comments in the files are in English. The log lines and identifiers are in German, as they were recorded. A glossary is at the end of [`tests/README.md`](tests/README.md).

**Warning:** The test senders write all slots, including slot 1. Do not run them while real DMX fixtures are connected to the line.

## Licence

See [`LICENSE`](LICENSE). The licence scheme is the same as in ESPHome (C++ files GPLv3, everything else MIT).

Author: RamsetTV
