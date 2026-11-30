# Test reports for the ESPHome DMX component (pull requests #22528 and #23521)

Pull request [#22528](https://github.com/esphome/esphome/pull/22528) was closed on 2026-11-29. Its author split it into [#23521](https://github.com/esphome/esphome/pull/23521) (send, receive, light, number, sensor) and [#23522](https://github.com/esphome/esphome/pull/23522) (RDM). I repeated my tests with #23521 the same evening. On 2026-11-30 the author pushed a new head, and I ran follow-up tests on it. The follow-up tests come first, the retest of 2026-11-29 next. Sections 1 to 6 are the report on #22528 from 2026-11-28 and are unchanged.

All numbers come from the logs in [`logs/`](logs/). The firmware that produced each log is listed in [`tests/README.md`](tests/README.md).

## Follow-up tests of pull request #23521 (2026-11-30)

On 2026-11-30 the author of #23521 pushed a new head, `95ed3eb7`. I measured the old head (`65ab3a4e`, the one of the retest) and the new head on the same hardware, one after the other. I also tested several points that I had found while reading the source code of the component.

- The new head fixes three problems that I could reproduce on the old head. The main loop is no longer held up while a light transition runs (T1). `tx_interval` is kept during a transition (T2). A sensor with a `timeout` filter no longer reports a timeout on a constant value while frames keep arriving (T3).
- Short frames are not lost (T7). My code review had claimed that they are. The measurement shows that this claim does not hold.
- Two points are the same as before in the new head. A sensor keeps its last value when the signal disappears (T8). A hub in mode `tx` without a light or number platform sends nothing (T9).
- The new head publishes every received sample. With constant values this raises the number of published states from 0 to about 157 per second for 10 sensors. The effect on the main loop and on free memory is small (T6).
- Pinning `esp_dmx` to a commit works (T5).
- My own change to the receive loop (T4b) did not help in a meaningful way. I do not propose it.

### What was tested

| Item | Value |
|---|---|
| Component before | unchanged, commit `65ab3a4e` of branch `dmx-core` |
| Component after | unchanged, head `95ed3eb7c5dd030fc190a4ebc07e662a396937d1` (the author's fixes) |
| How the component is included | as a local `external_components` folder, so that every firmware uses exactly one of the two versions. The folders are not part of this repository, see [`tests/README.md`](tests/README.md). |
| Software | ESPHome 2026.12.0-dev installed from the branch of the pull request (same installation as for the retest), ESP-IDF 6.1.1, esp_dmx at commit `56a9ba4e` |
| Hardware | the same two boards as in section 2, connected with one DMX cable and terminated at both ends |
| My receiver for T1, T2, T9 | the checking receiver `ir-rf-dmx-test12rx` (binary of 2026-11-28, ESPHome 2026.11.1) |
| Slots 1 to 13 | the test senders of this run do not write slots 1 to 13. Only T4b uses the stress sender, which writes all slots. |

What the author changed between the two heads, as I read it in the code: `dmx_wait_sent` is called with 0 instead of 30 ms. A frame is sent only when `tx_interval` has elapsed. Sensors publish every received sample. The log line `Light write` and the call of `enable_tx()` in `write_state` are removed. The mode is written as text. `rts_pin` is optional. The receive code is the same as before: one call of `dmx_receive_num` with a wait time of 1 tick per pass of the main loop.

| Test | Question | Duration of the log capture |
|---|---|---|
| T1 | Is the main loop held up while lights fade? | 160 s per run, 3 runs |
| T2 | Is `tx_interval: 1s` kept while a light fades? | 190 s per run, 2 runs |
| T3 | Does the `timeout` filter fire on a constant value? | 75 s per run, 2 runs |
| T4b | Does a loop in the receive code help with the stress sender? | 600 s per run, 2 runs |
| T5 | Does the build work with `esp_dmx` pinned to a commit? | 75 s |
| T6 | What does publishing every sample cost? | 120 s per run, 3 runs |
| T7 | Are frames shorter than 512 slots lost? | 60 s per run, 3 runs |
| T8 | What does a sensor show when the signal disappears? | 170 s |
| T9 | Does a hub without light and number platform send? | 60 s |

All runs were automated: the script uploads the firmware to the two boards over WiFi, records the logs of both boards and evaluates them. The firmware that produced each log is listed in [`tests/README.md`](tests/README.md). The log files start with `pr23521_followup_`.

### T1: main loop during light transitions

Three lights (dimmer, RGB, RGBW) fade up and down with a transition of 8 s in a cycle of 40 s. The firmware measures the interval between two passes of the main loop. The table separates the seconds with a running transition (fade) from the seconds without one (steady). The reference run sends the same commands without a transition.

| Run | Mean interval fade | Mean interval steady | Difference | Longest interval |
|---|---|---|---|---|
| before (`65ab3a4e`) | 21.11 ms | 16.23 ms | +4.87 ms | 43.3 ms |
| after (`95ed3eb7`) | 16.20 ms | 16.14 ms | +0.06 ms | 36.1 ms |
| reference without transitions (`95ed3eb7`) | 16.15 ms | 16.16 ms | -0.01 ms | 35.3 ms |

The runtime statistics of ESPHome show the cause. During a transition the `dmx` component needed 3.256 ms per call on average with the old head (longest call 20.22 ms), against 0.028 ms in the steady phases. With the new head it is 0.038 ms during a transition (0.37 ms at most). On the line, the receiver counted 41.2 frames/s during transitions with the old head and 31.0 frames/s otherwise. With the new head it is 30.9 and 31.0 frames/s.

ESPHome warns only above 50 ms, so no warning appeared in any run. The log of the old head contains 8,385 lines `Light write` in this run. The new head does not write this line. The log in this repository keeps the first 100 of these lines.

The automatic evaluation of my script has a threshold of 5 ms and therefore prints "not braked" for all three runs. I ignore that wording. The numbers above are the result.

### T2: `tx_interval` during a transition

`tx_interval: 1s`. A dimmer fades up in 6 s, stays, fades down in 6 s and stays, in a cycle of 60 s. The receiver counts the frames per second in each phase.

| Phase | before | after |
|---|---|---|
| fade up | 31.78 frames/s | 1.00 frames/s |
| steady (high) | 1.00 frames/s | 0.99 frames/s |
| fade down | 33.83 frames/s | 0.95 frames/s |
| steady (low) | 1.00 frames/s | 1.00 frames/s |
| all transitions | 32.91 frames/s | 0.97 frames/s |

With the old head the sender ignored `tx_interval` as long as values changed. With the new head it keeps the interval.

My checking receiver logs `DMX signal lost` when the gap between two frames is longer than its own timeout. At one frame per second it did so 16 times (before) and 31 times (after). This is the message of my receiver component, not of the component under test. I did not look into it further.

### T3: `timeout` filter on a constant value

The sender writes slot 30 = 77 (constant), slot 31 alternating between 10 and 20 every 2 s, and a frame counter on slot 32. The receiver has three sensors. A30 on slot 30 has no filter. B30 on slot 30 has `timeout: 5s` with the value -1. D31 on slot 31 has the same filter and serves as a control.

| Component | Frames/s taken | Samples published by B30 | State of B30 |
|---|---|---|---|
| before (`65ab3a4e`) | 22.5 | 0 in 86 s | -1 (timed out) |
| after (`95ed3eb7`) | 15.4 | 1,340 in 87 s (15.4/s) | 77 |

With the old head an unchanged value is not published. The filter therefore ran into its timeout after 5 s, although frames arrived all the time. The control sensor D31 never timed out in either run.

The timeout of the old head happened before the log capture started. The automatic evaluation therefore reports "did not time out" for this run. I read the state afterwards from the event stream of the web server of the receiver: A30 77, B30 -1, D31 20. That reading is in [`logs/pr23521_followup_t3_vor_check.txt`](logs/pr23521_followup_t3_vor_check.txt). The German text in this file was written during the run. It is not output of the evaluation script.

The first two attempts of this run stopped because the upload to the sending board was reset (`curl: (56)`). The board kept its old firmware. The third attempt worked and is the log in this repository.

### T4b: loop in the receive code

I changed the receive branch of `loop()` in the new head so that it takes up to 16 pending packets per pass instead of one (about 12 lines, [`tests/followup_t4b_loop.diff`](tests/followup_t4b_loop.diff)). The first call waits 1 tick, the others do not wait. I compared it with the unmodified new head. The sender is the stress sender of section 3, 10 minutes per run. The checker takes a sample of all 512 slots after every packet, as in the retest.

| Run | Samples | complete | mixed from two frames | Samples/s |
|---|---|---|---|---|
| unmodified new head | 5,751 | 5,745 (99.9 %) | 6 | 9.2 |
| with my loop | 6,238 | 6,228 (99.8 %) | 10 | 10.0 |

Samples per sender mode:

| Sender mode | Frames/s sent | unmodified | with my loop |
|---|---|---|---|
| 512 slots, back to back | 39.4 | 246 in 72 s | 306 in 72 s |
| 512 slots, 3 ms pause | 28.7 | 982 in 78 s | 1,084 in 72 s |
| 24 slots, back to back | 678.7 | 864 in 72 s | 946 in 72 s |
| 200 slots, back to back | 96.0 | 189 in 72 s | 195 in 69 s |
| 13 slots, 30 ms pause | 30.9 | 910 in 72 s | 976 in 70 s |

The loop raises the number of samples by about 8 %. The share of complete samples does not improve. The unmodified new head behaves as in the retest (6 of 5,751 samples incomplete, against 4 of 5,516). My change does not help in a meaningful way, and I am not proposing it.

All 6 mixed samples of the unmodified run fall into report intervals in which the sender changed its mode. In the modified run, 7 of 10 do. The other 3 are in the first report after the receiver had started. In each run the log capture lost its connection once (the stream of the sender in the unmodified run, the stream of the receiver in the modified run). The counters in the log lines are totals since the start.

### T5: `esp_dmx` pinned to a commit

The component of the new head takes `esp_dmx` from the branch `fix/cmake-esp-driver-gptimer`. I changed one line in `__init__.py` of a local copy. `ref="fix/cmake-esp-driver-gptimer"` became `ref="56a9ba4ef126f798a9a5bc9558796af416f3b03c"` ([`tests/followup_t5_pin_esp_dmx.diff`](tests/followup_t5_pin_esp_dmx.diff)).

| Check | Result |
|---|---|
| Build | works |
| `dependencies.lock` in the build folder | contains commit `56a9ba4e` |
| Receiving | slot 30 = 77 in all 86 reports, slot 31 alternating, 1,346 samples in 87 s (15.5/s) |
| Warnings at boot | 3, all generic hints of ESPHome (`flash_chip`, `minimum_chip_revision`, `sram1_as_iram`), unrelated to the change |

The branch of the author currently points to the same commit `56a9ba4e`. This test therefore shows only that pinning works. It does not show what happens when the branch moves. My script prints "not passed" for this stage because it counts the three boot hints as warnings. I ignore that wording as well.

### T6: load from publishing every sample

The sender sends constant values (slot 30 = 77) at about 31 frames/s. The receiver has sensors without a filter on constant or almost constant slots.

| Run | Sensors | Published samples/s | Frames/s taken | Main loop, mean (longest) | Lowest free heap |
|---|---|---|---|---|---|
| before | 10 | 0.0 | 23.1 | 16.72 ms (36.1 ms) | 185,112 bytes |
| after | 10 | 157.2 | 15.7 | 18.48 ms (38.1 ms) | 182,492 bytes |
| after | 1 | 17.3 | 17.3 | 17.28 ms (34.1 ms) | 185,592 bytes |

With the old head, unchanged values are not published, so 10 sensors published nothing. With the new head every sensor publishes every sample it takes. The web server of the receiver passed on 156.6 state events/s to my PC in the run with 10 sensors, so it kept up. The load is uncritical for the main loop (+1.76 ms) and for free memory (-2,620 bytes).

The number of frames that the main loop takes per second is lower with the new head (15.7 and 17.3 against 23.1). I did not look into why. I did not build a variant with 5 sensors.

### T7: short frames

The review claimed that frames shorter than 512 slots are lost. I tested this with my own sender at 30.9 frames/s and a fixed frame length. The receiver has sensors on slots 20 and 24 (inside every frame) and on slot 60. The slots hold known constant values. The receiver counts the samples through a frame counter on slot 22.

| Frame length | Frames/s taken | Share of the frames sent | Wrong values |
|---|---|---|---|
| 25 slots | 13.8 | 45 % | 0 |
| 100 slots | 10.4 | 33 % | 0 |
| 512 slots (control) | 15.7 | 51 % | 0 |

Short frames are not lost. At every length, between a third and a half of the frames reach the sensors. In the 25-slot run, slot 60 lies outside the frame. Its sensor correctly delivered no sample, and its value stayed at -1. In the 100-slot run, slot 60 lies inside the frame and delivered 10.4 samples/s like the others.

The receiver logged `Ignoring invalid DMX packet size` 5 times in the 512-slot run and `DMX error` once in the 100-slot run. I did not look into these messages.

### T8: signal loss

The sender transmits for 30 s, pauses for 20 s and transmits for 30 s again. The receiver has a sensor without a filter and a sensor with `timeout: 5s` (value -1) on slot 30, and a sensor on slot 31.

| | While frames arrive | During the pause |
|---|---|---|
| sensor without filter | 15.6 to 16.2 samples/s | no sample, the value stays 77, no `unavailable` or NaN state |
| sensor with `timeout: 5s` | same | -1 after 5.4 s |

After the pause the first sample arrived after 0.5 s, and the sensor with the filter was back at 77 after 0.5 s. A sensor without a `timeout` filter shows an old value for as long as the signal is missing.

### T9: hub in mode `tx` without light or number platform

The hub is in mode `tx` and has no light and no number platform. A lambda calls `set_slot(30, x)` once per second, 72 times in total. My receiver counted 0 frames on the line in 72 s. None of its 71 report lines showed a signal. No log message appeared. With this configuration the component does not send, and it does not say so.

### Not covered by the follow-up tests

- RDM. It is in pull request #23522.
- A commercial lighting console or commercial fixtures. One of my own boards was at each end of the cable in every run.
- The sensor platform as an entity in Home Assistant, and the light platform with gamma values other than 1.0 or with control from Home Assistant.
- T6 only with 1 and 10 sensors and constant values. Many sensors with changing values were not tested.
- T7 only with my own sender and the lengths 25, 100 and 512 slots.
- T8 with one pause of 20 s.
- T5 does not show what happens when the branch of `esp_dmx` moves.
- The other points of the code review, for example the default gamma, the rounding in the number platform and the rate of the error log lines.
- A released ESPHome version. All firmware that contains the component was built on the branch of the pull request.
- Long-term runs. The runs lasted 60 s to 10 min.

## Retest of pull request #23521 (2026-11-29)

The receive problem described in section 4.3 no longer occurs. With the stress sender, 4 of 5,516 samples were incomplete. On 2026-11-28 it was 14,343 of 25,304. Sending worked without errors again. There was no crash, no restart and no warning from the component.

### What was tested

| Item | Value |
|---|---|
| Component | unchanged, branch `dmx-core` of the pull request, commit `65ab3a4e` |
| Software | ESPHome 2026.12.0-dev installed from that branch, ESP-IDF 6.1.1, esp_dmx at commit `56a9ba4e` |
| Hardware | the same two boards as in section 2, connected with one DMX cable and terminated at both ends |
| My senders and receivers | The steady sender and the two checking receivers are the binaries of 2026-11-28 (ESPHome 2026.11.1). The stress sender was rebuilt with WiFi so that it can be updated over the air. |

Later commits up to `5598f622` do not change `dmx.cpp` or `dmx.h`. They change the validation and let the number platform publish its state. I did not test them separately.

The component was not modified this time. The diagnostic counters of section 4.3 (packet sizes, loop interval) are therefore not available for these runs.

### Receiving (`mode: rx`)

| Sender | Duration | Samples | complete | leading part new, rest older |
|---|---|---|---|---|
| steady sender, 512 slots, 28.7 frames/s | 240 s | 3,275 | 3,275 | 0 |
| stress sender | 10 min | 5,516 | 5,512 | 4 |

Of the 5,512 complete samples, 1,754 had 512 slots, 381 had 200, 1,660 had 24 and 1,717 had 13. Slot 2 matched slot 1 in every sample.

Three of the four incomplete samples fall into the second in which the sender changed its mode (twice from 13 to 512 slots, once from 24 to 200). The fourth happened in the first seconds after the receiver had started. While the sender stayed in one mode, every sample was complete.

The main loop sees fewer packets than before, about 9 per second in the stress run instead of about 42. The rate depends on the sender mode:

| Sender mode | Frames per second sent | Samples per second |
|---|---|---|
| 512 slots, back to back | 39.4 | 3.6 |
| 512 slots, 3 ms pause | 28.7 | 10.2 |
| 24 slots, back to back | 676 | 12.1 |
| 200 slots, back to back | 96.0 | 3.0 |
| 13 slots, 30 ms pause | 30.9 | 14.3 |

A sample is counted whenever slot 1 shows a new frame number in the main loop. With the steady sender the rate is 12 per second, the same as on 2026-11-28. I did not look into why frames that are sent back to back arrive less often.

### Sending (`mode: tx`)

| Test | Duration | Result |
|---|---|---|
| Pattern written with `set_slots(1, buf, 512)`, a new pattern every 100 ms, the receiver checks every frame | about 5 min | 10,405 frames of 512 slots, 0 faulty, no pattern number skipped, 32.3 to 32.7 frames/s, no warning |
| Light platform (dimmer, rgb, rgbw) and number platform, a new set of values every 4 s | about 160 s | 41 steps, every set of values arrived correctly and in the right order, 31.2 frames/s |

`dmx_wait_sent` never returned false.

In the light and number test the receiver reports the slots once per second. 138 of 162 reports matched one of the five sets of values exactly. The other 24 were taken at a step change and show the new number value together with the old light values. My test firmware sets the three lights and the number in the same lambda. The log of the sender shows the `Light write` lines after the line of my lambda, so the number reaches the DMX buffer first and the lights follow a moment later. A frame that is sent in between carries both. No report contained a value that was not part of the test. On 2026-11-28 this did not show (146 of 146).

The line `Light write: type=... values=...` is still logged at level INFO for every light change, 123 times in this run.

### Not covered by the retest

- RDM. It is now in pull request #23522.
- The sensor platform, entities in Home Assistant and the other points listed in section 6.
- A released ESPHome version. All firmware that contains the component was built on the branch of the pull request.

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
- The retest of 2026-11-29 was prepared, run and evaluated with AI assistance as well. The runs were automated. I set up the boards and the wiring beforehand.
- The follow-up tests of 2026-11-30 were prepared, run and evaluated with AI assistance as well. The runs were automated. I set up the boards and the wiring beforehand. The code review that led to T7, T8 and T9 was also done with AI assistance. It is based on reading the source code only. I checked the claims that I report here on the hardware. The claim that short frames are lost did not hold up.

## 8. Contents of this repository

- [`components/dmx512_rx/`](components/dmx512_rx/) – my receive component
- [`tests/`](tests/) – all test configurations and check programs (senders, receivers, sample checker). The files ending in `_pr23521` and `ir-rf-dmx-test5_wifi.yaml` belong to the retest. The files starting with `followup_`, `dmx_nachtest.h` and `dmx_nachtest2.h` belong to the follow-up tests, with the two diffs of T4b and T5.
- [`pr22528_local_changes/`](pr22528_local_changes/) – the two diagnostic patches (used for #22528 only)
- [`logs/`](logs/) – the logs of all runs named above. The logs of the retest start with `pr23521_`, those of the follow-up tests with `pr23521_followup_`.

The comments in the files are in English. The log lines and identifiers are in German, as they were recorded. A glossary is at the end of [`tests/README.md`](tests/README.md).

**Warning:** The test senders write all slots, including slot 1. Do not run them while real DMX fixtures are connected to the line.

## Licence

See [`LICENSE`](LICENSE). The licence scheme is the same as in ESPHome (C++ files GPLv3, everything else MIT).

Author: RamsetTV
