# Test firmware and how the logs were produced

All tests ran on two identical boards (classic ESP32 DevKit, isolated RS-485 transceiver ISO3082, DE and /RE connected together to GPIO4, RX on GPIO16, TX on GPIO17, UART 1). The boards were connected with one DMX cable (1 m, 120 Ω termination on both boards). The software was ESPHome 2026.11.1, with ESP-IDF 5.5.6. The retest and the follow-up tests used ESPHome 2026.12.0-dev with ESP-IDF 6.1.1, except for the checking receivers that were used as built on 2026-11-28.

The comments in the files are in English. **The log strings and identifiers are in German.** They were left as recorded, so that the logs match the firmware that produced them. A glossary is at the end of this page.

## Which firmware produced which log

The table lists the runs in the order in which they were made, from the report of 2026-11-28 to the evening tests of 2026-11-30. The main [`README.md`](../README.md) shows the test series the other way round, with the newest first.

| Test | Sender board | Receiver board | Log file(s) in `../logs` |
|---|---|---|---|
| PR component receiving, stress sender, `rdm: false` | `ir-rf-dmx-test5` | `ir-rf-dmx-test6` | `pr22528_rx_stress-sender_rdm-off.txt` |
| same, `rdm: true` | `ir-rf-dmx-test5` | `ir-rf-dmx-test9a` | `pr22528_rx_stress-sender_rdm-on.txt` |
| same, with counters | `ir-rf-dmx-test5` | `ir-rf-dmx-test7` | `pr22528_rx_stress-sender_diag.txt` |
| same, with counters, no Bluetooth | `ir-rf-dmx-test5` | `ir-rf-dmx-test9b` | `pr22528_rx_stress-sender_diag_no-bluetooth.txt` |
| same, with counters, `dmx_receive` waits 30 ticks | `ir-rf-dmx-test5` | `ir-rf-dmx-test9c` | `pr22528_rx_stress-sender_diag_wait-30-ticks.txt` |
| PR component receiving, steady sender, with counters | `ir-rf-dmx-test11tx` | `ir-rf-dmx-test7` | `pr22528_rx_steady-sender_diag.txt` |
| same, `dmx_receive` waits 30 ticks | `ir-rf-dmx-test11tx` | `ir-rf-dmx-test9c` | `pr22528_rx_steady-sender_diag_wait-30-ticks.txt` |
| PR component sending a pattern through `set_slots()` | `ir-rf-dmx-test10tx` | `ir-rf-dmx-test10rx` | `pr22528_tx_pattern_sender.txt`, `pr22528_tx_pattern_receiver.txt` |
| PR component sending through its light and number platforms | `ir-rf-dmx-test12tx` | `ir-rf-dmx-test12rx` | `pr22528_tx_light-number_sender.txt`, `pr22528_tx_light-number_receiver.txt` |
| `dmx512_rx` receiving, stress sender | `ir-rf-dmx-test5` | `ir-rf-dmx-test4` | `dmx512_rx_stress-sender.txt` |
| same, plus forced flash writes every second | `ir-rf-dmx-test5` | `ir-rf-dmx-test8b` | `dmx512_rx_stress-sender_flash-stress.txt` |
| `dmx512_rx` receiving, steady sender | `ir-rf-dmx-test11tx` | `ir-rf-dmx-test4` | `dmx512_rx_steady-sender.txt` |
| Retest, component of #23521 receiving, steady sender | `ir-rf-dmx-test11tx` | `ir-rf-dmx-test6_pr23521` | `pr23521_rx_steady-sender.txt` |
| Retest, component of #23521 receiving, stress sender | `ir-rf-dmx-test5_wifi` | `ir-rf-dmx-test6_pr23521` | `pr23521_rx_stress-sender.txt`, `pr23521_rx_stress-sender_sender.txt` |
| Retest, component of #23521 sending a pattern through `set_slots()` | `ir-rf-dmx-test10tx_pr23521` | `ir-rf-dmx-test10rx` | `pr23521_tx_pattern_sender.txt`, `pr23521_tx_pattern_receiver.txt` |
| Retest, component of #23521 sending through its light and number platforms | `ir-rf-dmx-test12tx_pr23521` | `ir-rf-dmx-test12rx` | `pr23521_tx_light-number_sender.txt`, `pr23521_tx_light-number_receiver.txt` |
| Follow-up, T1, old head, three lights fading | `followup_t1_tx_fade_before` | `ir-rf-dmx-test12rx` | `pr23521_followup_t1_vor_sender.txt`, `pr23521_followup_t1_vor_receiver.txt` |
| Follow-up, T1, new head, three lights fading | `followup_t1_tx_fade_after` | `ir-rf-dmx-test12rx` | `pr23521_followup_t1_nach_sender.txt`, `pr23521_followup_t1_nach_receiver.txt` |
| Follow-up, T1, new head, same commands without transition | `followup_t1_tx_reference` | `ir-rf-dmx-test12rx` | `pr23521_followup_t1_referenz_sender.txt`, `pr23521_followup_t1_referenz_receiver.txt` |
| Follow-up, T2, old head, `tx_interval: 1s` during a fade | `followup_t2_tx_before` | `ir-rf-dmx-test12rx` | `pr23521_followup_t2_vor_sender.txt`, `pr23521_followup_t2_vor_receiver.txt` |
| Follow-up, T2, new head | `followup_t2_tx_after` | `ir-rf-dmx-test12rx` | `pr23521_followup_t2_nach_sender.txt`, `pr23521_followup_t2_nach_receiver.txt` |
| Follow-up, T3, old head, `timeout` filter on a constant value | `followup_t3_tx` | `followup_t3_rx_before` | `pr23521_followup_t3_vor_sender.txt`, `pr23521_followup_t3_vor_receiver.txt`, `pr23521_followup_t3_vor_check.txt` |
| Follow-up, T3, new head | `followup_t3_tx` | `followup_t3_rx_after` | `pr23521_followup_t3_nach_sender.txt`, `pr23521_followup_t3_nach_receiver.txt` |
| Follow-up, T5, new head, `esp_dmx` pinned to a commit | `followup_t3_tx` | `followup_t5_rx_pinned` | `pr23521_followup_t5_pin_sender.txt`, `pr23521_followup_t5_pin_receiver.txt` |
| Follow-up, T6, old head, 10 sensors | `followup_t3_tx` | `followup_t6_rx_before_10sensors` | `pr23521_followup_t6_vor_sender.txt`, `pr23521_followup_t6_vor_receiver.txt` |
| Follow-up, T6, new head, 10 sensors | `followup_t3_tx` | `followup_t6_rx_after_10sensors` | `pr23521_followup_t6_nach10_sender.txt`, `pr23521_followup_t6_nach10_receiver.txt` |
| Follow-up, T6, new head, 1 sensor | `followup_t3_tx` | `followup_t6_rx_after_1sensor` | `pr23521_followup_t6_nach1_sender.txt`, `pr23521_followup_t6_nach1_receiver.txt` |
| Follow-up, T7, frames of 25 slots | `followup_t7_tx_25slots` | `followup_t7_rx` | `pr23521_followup_t7_s25_sender.txt`, `pr23521_followup_t7_s25_receiver.txt` |
| Follow-up, T7, frames of 100 slots | `followup_t7_tx_100slots` | `followup_t7_rx` | `pr23521_followup_t7_s100_sender.txt`, `pr23521_followup_t7_s100_receiver.txt` |
| Follow-up, T7, frames of 512 slots | `followup_t7_tx_512slots` | `followup_t7_rx` | `pr23521_followup_t7_s512_sender.txt`, `pr23521_followup_t7_s512_receiver.txt` |
| Follow-up, T8, signal loss | `followup_t8_tx` | `followup_t8_rx` | `pr23521_followup_t8_pause_sender.txt`, `pr23521_followup_t8_pause_receiver.txt` |
| Follow-up, T9, hub in mode `tx` without light and number | `followup_t9_tx` | `ir-rf-dmx-test12rx` | `pr23521_followup_t9_hub_sender.txt`, `pr23521_followup_t9_hub_receiver.txt` |
| Follow-up, T4b, new head unmodified, stress sender | `ir-rf-dmx-test5_wifi` | `followup_t4b_rx_base` | `pr23521_followup_t4b_basis_sender.txt`, `pr23521_followup_t4b_basis_receiver.txt` |
| Follow-up, T4b, new head with my receive loop, stress sender | `ir-rf-dmx-test5_wifi` | `followup_t4b_rx_loop` | `pr23521_followup_t4b_schleife_sender.txt`, `pr23521_followup_t4b_schleife_receiver.txt` |
| Evening, head `f77a9662` unchanged, build only (compile error) | - | `followup_t8_rx_f77a9662_unpatched` | `pr23521_followup_f77a9662_build-error.txt` |
| Evening, T9 again, patched head | `followup_t9_tx_patched` | `ir-rf-dmx-test12rx` | `pr23521_followup_t9_patched_sender.txt`, `pr23521_followup_t9_patched_receiver.txt` |
| Evening, T2 again, patched head | `followup_t2_tx_patched` | `ir-rf-dmx-test12rx` | `pr23521_followup_t2_patched_sender.txt`, `pr23521_followup_t2_patched_receiver.txt` |
| Evening, T8 again, patched head, built-in timeout 5 s | `followup_t8_tx` | `followup_t8_rx_patched` | `pr23521_followup_t8_patched_sender.txt`, `pr23521_followup_t8_patched_receiver.txt` |
| Evening, T8 again, patched head, `timeout: 0s` | `followup_t8_tx` | `followup_t8_rx_patched_timeout_off` | `pr23521_followup_t8_patched_timeout-off_sender.txt`, `pr23521_followup_t8_patched_timeout-off_receiver.txt` |
| Evening, T10, number platform and sensor with `channel_id` | `followup_t10_tx_number` | `followup_t10_rx_channel_id` | `pr23521_followup_t10_number-sensor_sender.txt`, `pr23521_followup_t10_number-sensor_receiver.txt`, `pr23521_followup_t10_number-sensor_steps.txt` |
| Evening, T10 with the NaN fix for an invalid channel | `followup_t10_tx_number` | `followup_t10_rx_channel_id_fix` | `pr23521_followup_t10_channel-fix_sender.txt`, `pr23521_followup_t10_channel-fix_receiver.txt`, `pr23521_followup_t10_channel-fix_steps.txt` |
| Evening, validation and compile runs | - | `followup_validation/V*.yaml`, `followup_validation/K*.yaml` | `pr23521_followup_validation_V*.txt`, `pr23521_followup_validation_K*_summary.txt` |
| Regression, head `c9f641b7` unchanged, build of a light (link error) | - | `followup_c9f641b7_t2_tx_unchanged` | `pr23521_followup_c9f641b7_build-error_light-tx.txt`, `pr23521_followup_c9f641b7_build-error_light-fade.txt` |
| Regression, T9, hub in mode `tx` without light and number | `followup_c9f641b7_t9_tx` | `ir-rf-dmx-test12rx` | `pr23521_followup_c9f641b7_t9_sender.txt`, `pr23521_followup_c9f641b7_t9_receiver.txt` |
| Regression, T2, `tx_interval: 1s` (head plus two `defines.h` lines) | `followup_c9f641b7_t2_tx_defines` | `ir-rf-dmx-test12rx` | `pr23521_followup_c9f641b7_t2_sender.txt`, `pr23521_followup_c9f641b7_t2_receiver.txt` |
| Regression, T1, three lights fading (head plus two `defines.h` lines) | `followup_c9f641b7_t1_tx_fade_defines` | `ir-rf-dmx-test12rx` | `pr23521_followup_c9f641b7_t1_sender.txt`, `pr23521_followup_c9f641b7_t1_receiver.txt` |
| Regression, T8, built-in timeout of the head | `followup_t8_tx` | `followup_c9f641b7_t8_rx` | `pr23521_followup_c9f641b7_t8_sender.txt`, `pr23521_followup_c9f641b7_t8_receiver.txt` |
| Regression, T11 A, number platform and `channel_id` sensor | `followup_c9f641b7_t11_tx_number` | `followup_c9f641b7_t11_rx_channel_id` | `pr23521_followup_c9f641b7_t11a_number-channel_sender.txt`, `..._receiver.txt`, `..._steps.txt` |
| Regression, T11 B, 25-slot frames, unchanged head | `followup_t7_tx_25slots` | `followup_c9f641b7_t11_rx_channel_id` | `pr23521_followup_c9f641b7_t11b_short-frames_sender.txt`, `..._receiver.txt`, `..._steps.txt` |
| Regression, T12 A, fix for fixed sensors, full frames | `followup_c9f641b7_t11_tx_number` | `followup_c9f641b7_t11_rx_channel_id_static_fix` | `pr23521_followup_c9f641b7_t12a_static-fix_full-frames_sender.txt`, `..._receiver.txt`, `..._steps.txt` |
| Regression, T12 B, fix for fixed sensors, 25-slot frames | `followup_t7_tx_25slots` | `followup_c9f641b7_t11_rx_channel_id_static_fix` | `pr23521_followup_c9f641b7_t12b_static-fix_short-frames_sender.txt`, `..._receiver.txt`, `..._steps.txt` |
| Regression, validation and compile runs on `c9f641b7` | - | `followup_validation_c9f641b7/V*.yaml`, `M*.yaml`, `K*.yaml` | `pr23521_followup_validation_c9_V*.txt`, `..._M*.txt`, `..._K*_summary.txt` |
| Regression, T13 A, receiver on UART 2, sender on UART 1 | `followup_c9f641b7_t11_tx_number` | `followup_c9f641b7_t13_rx_uart2` | `pr23521_followup_c9f641b7_t13a_uart2-receiver_sender.txt`, `..._receiver.txt`, `..._steps.txt` |
| Regression, T13 B, sender on UART 2, receiver on UART 1 | `followup_c9f641b7_t13_tx_uart2` | `followup_c9f641b7_t11_rx_channel_id` | `pr23521_followup_c9f641b7_t13b_uart2-sender_sender.txt`, `..._receiver.txt`, `..._steps.txt` |
| Head `d6dae92e`, build only (light and receiver), not run | `followup_d6dae92e_t2_tx_light` | `followup_d6dae92e_t11_rx_channel_id` | `pr23521_followup_d6dae92e_build_summary.txt` |
| RDM test (#23522), runs 1 to 3, head `cacef21a` unchanged | `rdm23522_console` (+ `rdm23522_console.h`) | `rdm23522_responder` | `rdm23522_run1_console.txt`, `rdm23522_run1_responder.txt`, `rdm23522_run2_*`, `rdm23522_run3_*` |
| RDM test (#23522), run 4, with `config.queue_size_max = 0` | `rdm23522_console` | `rdm23522_responder_queue0` | `rdm23522_run4_queue0_console.txt`, `rdm23522_run4_queue0_responder.txt` |

In the logs of the follow-up tests, `sender` is the board that sends and `receiver` is the board that receives. The name of the firmware inside each file (`ir-rf-nt1tx-f65` and so on) is the name in the first line of the log. The `Light write` lines of the old head in `pr23521_followup_t1_vor_sender.txt` and `pr23521_followup_t2_vor_sender.txt` are cut to the first 100, and a comment line in the log gives the number that was left out. `pr23521_followup_t3_vor_check.txt` is not a log of the board. It holds the states of the sensors that I read afterwards from the event stream of the web server of the receiver.

The logs of the evening tests (`t9_patched`, `t2_patched`, `t8_patched`, `t10_*`, `c9f641b7_*`) were cleaned the same way. The `*_steps.txt` files hold the steps of the script that set the numbers in T10. `pr23521_followup_f77a9662_build-error.txt` holds only the compiler error lines of the build, with the build paths removed. The `K*_summary.txt` files hold only the memory use and the `esp_dmx` source of the compile runs, not the full compiler log.

The first line of most logs contains the stage of the test runner (`Stufe`), the firmware image and the start time. Image names with a letter suffix (`test4c`, `test6b`, `test8c`) are later builds of the same YAML file.

## The two senders

- **Stress sender** (`ir-rf-dmx-test5`, `dmx_test_tx.h`): 250 kbaud 8N2, BREAK 100 us, MAB 12 us. The sender uses five modes in sequence. Each mode lasts 15 s: 512 slots without a pause between the frames, 512 slots with a 3 ms pause, 24 slots without a pause between the frames, 200 slots without a pause between the frames, 13 slots with a 30 ms pause. This is an intentionally extreme test case. A lighting console normally does not change the frame length during operation.
- **Steady sender** (`ir-rf-dmx-test11tx`): This sender always sends 512 slots with a 3 ms pause, at about 29 frames per second.

**Pattern.** Every frame contains a sequence number: slot 1 = number, slot 2 = 255 - number, slot i (from 3) = (number * 31 + i * 7) mod 256. Each slot value therefore shows which frame it came from. A frame that contains values of two different frames is detected.

## The two ways of checking

- **Every frame** (`dmx_test_pruefer.h`, used with `dmx512_rx`): A hook function in the interrupt handler checks each complete frame against the pattern and counts gaps in the frame number.
- **Samples** (`dmx_test_commit.h`, `dmx_test_commit_diag.h`, used with the PR component): The PR component does not provide access to individual frames. The main loop therefore reads all 512 slots after each new packet and evaluates these values.

## Building

1. Copy `secrets.yaml.example` to `secrets.yaml` and enter the WiFi name and password.
2. `dmx512_rx` is taken from `../components`.
3. The files that use the PR component expect it in `components_commit/dmx`, `components_commit_diag/dmx` and `components_commit_diag2/dmx` next to the YAML files. These folders are not part of this repository. See `../pr22528_local_changes/README.md`.
4. The files of the retest (`*_pr23521.yaml`, `ir-rf-dmx-test5_wifi.yaml`) need no local copy. They were built with ESPHome installed from the branch of pull request #23521 (`pip install git+https://github.com/KoenBreeman/ESPHome_fork@65ab3a4e3d69d5ee4ad0b12902473b3749ce2cc4`). `dmx512_rx` does not compile with ESP-IDF 6.1.1 because it includes `soc/uart_periph.h`. The two checking receivers were therefore used as built on 2026-11-28.

5. The files of the follow-up tests (`followup_*.yaml`, `dmx_nachtest.h`, `dmx_nachtest2.h`) use the component of pull request #23521 as a local external component. The component files are not part of this repository, they belong to the pull request. Put the six files `__init__.py`, `dmx.cpp`, `dmx.h`, `light.py`, `number.py` and `sensor.py` of the component (repository `KoenBreeman/ESPHome_fork`, branch `dmx-core`) in a folder `dmx` inside each of these folders next to the YAML files:
   - `components_pr23521_65ab3a4e/dmx`: the component at commit `65ab3a4e` (old head)
   - `components_pr23521_95ed3eb7/dmx`: the component at commit `95ed3eb7c5dd030fc190a4ebc07e662a396937d1` (new head)
   - `components_pr23521_95ed3eb7_pinned/dmx`: a copy of the new head with one line changed in `__init__.py`, see `followup_t5_pin_esp_dmx.diff` (line 183: `ref=` is the commit `56a9ba4ef126f798a9a5bc9558796af416f3b03c` instead of the branch name)
   - `components_pr23521_95ed3eb7_t4b/dmx`: a copy of the new head with `followup_t4b_loop.diff` applied to `dmx.cpp`
6. `followup_t4b_rx_loop.yaml` and `followup_t4b_rx_base.yaml` include `dmx_test_commit.h` from this folder. The T4b runs used the stress sender `ir-rf-dmx-test5_wifi`.

7. The files of the evening tests use these further component folders, built the same way from the repository `KoenBreeman/ESPHome_fork`, branch `dmx-core`:
   - `components_pr23521_f77a9662/dmx`: the component at head `f77a9662` (unchanged)
   - `components_pr23521_f77a9662_patched/dmx`: a copy of it with `followup_f77a9662_corrections.patch` applied (`git apply` from the root of the ESPHome source tree, paths are `esphome/components/dmx/...`)
   - `components_pr23521_f77a9662_patched_channelfix/dmx`: the same copy with `followup_channel_invalid_nan.patch` applied on top
   - `followup_validation/*.yaml` expect the first two folders one level above (`../components_pr23521_f77a9662*`). The WiFi values in them are dummy values.
   - `followup_c9f641b7_light_include.patch` is a proposal for the head `c9f641b7` (removes the `#include` that `light.py` adds to `main.cpp` with a trailing semicolon). It is not part of any of the firmware above.
   - Regression test of head `c9f641b7`: ESPHome was installed from the pull request at this commit (`pip install git+https://github.com/KoenBreeman/ESPHome_fork@c9f641b713e270fa80f257e802e15027533622ab`). Its `dmx` and `uart` are used by the firmware `followup_c9f641b7_*` without a local copy, except for two folders:
   - `components_pr23521_c9f641b7_defines/dmx`: the component of that commit with one line `#include "esphome/core/defines.h"` added in front of `#ifdef USE_LIGHT` in `dmx_light.cpp` and in `dmx_light.h` (used by `followup_c9f641b7_t1_tx_fade_defines.yaml` and `followup_c9f641b7_t2_tx_defines.yaml`)
   - `components_pr23521_c9f641b7_static/dmx`: the component of that commit with only `dmx.cpp` changed, so that fixed sensors behind the end of a frame publish NaN once (the first hunk of `followup_c9f641b7_proposal.patch`; used by `followup_c9f641b7_t11_rx_channel_id_static_fix.yaml`)
   - Head `d6dae92e`: ESPHome was installed from the pull request at this commit. The two `followup_d6dae92e_*.yaml` files use its `dmx` and `uart` without a local copy. They were only built.
   - T13 (`followup_c9f641b7_t13_*.yaml`) uses the unchanged core of the `c9f641b7` installation.
   - RDM test (#23522): the responder firmware `rdm23522_responder.yaml` was built with ESPHome installed from the pull request at head `cacef21a`, without a local component. `rdm23522_responder_queue0.yaml` expects a folder `components_pr23521_cacef21a_queue0/dmx` next to the YAML file: the component of that head with `rdm23522_queue_size_0.patch` applied. The console `rdm23522_console.yaml` takes `dmx` from `components_pr23521_95ed3eb7` (driver only) and includes `dmx_nachtest.h`, `dmx_nachtest2.h` and `rdm23522_console.h`. It sends RDM requests and DMX frames. Do not run it while real fixtures are connected: it writes slots 22, 30 and 60 and sends `SET 0x8001` to the responder it finds.
   - `followup_c9f641b7_proposal.patch` contains all changes of these two folders plus the removal of the `add_global` line from `light.py`. It applies to `c9f641b7`. `followup_c9f641b7_light_include.patch` contains only the last change and is part of it.
   - The senders of the evening tests write only slots from 30 on (T10: slots 30 and 60).

**Warning:** The senders write all slots, including slot 1. Do not run them while real DMX fixtures are connected to the line. The senders of the follow-up tests T1 to T3 and T5 to T9 write only slots from 30 on. The sender of T4b is the stress sender and writes all slots.

## Glossary for the log lines

| German in the logs | Meaning |
|---|---|
| `PRUEF n` | check line number n (every 3 s), per-frame check |
| `Signal` / `kein Signal` | signal present / no signal |
| `jetzt 512 Kanaele, 31.0 Rahmen/s` | currently 512 slots per frame, 31.0 frames per second |
| `geprueft N (512: a, 200: b, 24: c, 13: d, andere: e)` | frames checked, by frame length; `andere` = other lengths |
| `fehlerhaft` | frames whose content does not match the pattern |
| `Luecken N (verlorene Rahmen M)` | N gaps in the frame number, M frames missing in total |
| `doppelt` | frames with the same number as the previous frame (expected when the sender repeats a pattern) |
| `Ueberlaeufe` | UART FIFO overflows |
| `fremde Startcodes` | frames with a start code other than 0 |
| `Grenze unbewiesen` | BREAKs where the frame boundary could not be proven; both frames are discarded |
| `Laengenwechsel` | frames not delivered because their length differed from the length of the previous frame |
| `erste Abweichung: Laenge .. Kanal .. soll .. ist .. Nr ..` | first mismatch: frame length, slot, expected value, actual value, frame number |
| `ZUSTAND bei BREAK ... L0=.. H0=..` | receiver state when a BREAK was handled: L/H = line low/high, number = state of the UART receiver (0 = idle) |
| `COMMIT n` / `PROBE n` | sample-check line number n for the PR component |
| `Proben N (x je s)` | samples taken (per second) |
| `ganz 512` | all 512 slots come from the same frame |
| `genau 200` / `24` / `13` | the leading part from the new frame is exactly 200 / 24 / 13 slots long (matches a sender mode) |
| `Mischung aus zwei Rahmen` / `Mischung` | the leading part from the new frame has a different length; the remaining slots contain older values |
| `Rest = Vorgaenger` | ... and the remaining slots come exactly from the previous frame |
| `Ausreisser-Proben`, `erster Ausreisser` | "outlier" counter; it was found not to be a valid error indicator and is **not** used in the results |
| `Kopf falsch` | slot 2 does not match slot 1 |
| `max Abschnitte` | largest number of contiguous sections in one sample |
| `nicht gesehen N in M Spruengen` | frames that the main loop did not see (the frame number jumped M times, N frames in total); this is expected with sampling |
| `erste Mischung: Anfang .. Nr .. Rest-Nr ..` | first mix: length of the leading part, its frame number, frame number of the rest |
| `DIAG n` | counter line number n from the diagnostic copy of the PR component |
| `Aufrufe N, mit Paket M` | calls of `dmx_receive`, calls that returned a packet |
| `Paketgroesse 513: a, 201: b, 25: c, 14: d, anders: e (min .., max ..)` | reported packet sizes (start code included); `anders` = other sizes |
| `Fehlercode ok N, zu kurz N, anders N` | packet error code: ok / too short / other |
| `Rueckgabe ungleich Groesse` | return value of `dmx_receive` differed from the packet size |
| `Schleife im Mittel x ms, laengste y ms` | interval between calls of the component's `loop()`: mean and longest |
| `Anfang gegen gemeldete Groesse: gleich / kleiner / groesser` | length of the new leading part compared with the reported packet size: equal / smaller / larger |
| `SENDER n: Muster gesetzt, Nummer k` | sender line: pattern number k was written with `set_slots()` |
| `SENDER: N Rahmen gesendet (x je s)` | frames sent (per second) |
| `SENDER: Betriebsart n (.. Kanaele, Rahmen an Rahmen), seit s s` | stress sender with WiFi: current mode n (slots per frame; `Rahmen an Rahmen` = frames back to back, `Pause` = pause between frames), s seconds in this mode |
| `LOOP: n=.. mittel=.. max=.. ueber30=.. ueber50=.. ueber100=.. gesamtmax=..` | follow-up tests: once per second, the intervals between two passes of the main loop in the last second: number, mean, longest, number above 30 / 50 / 100 ms, longest since start |
| `NEBELWACHE: ok, Kanaele 1-13 sind 0 (n Pruefungen, Verletzungen v)` | the sender checks that slots 1 to 13 of its send buffer are 0 (every 5th check is logged). `VERLETZT` would mean that one of them was not 0. |
| `PHASE name (Uebergang n s)` | follow-up tests T1, T2, T8: a phase of the test cycle starts (`fade_auf` = fade up, `fade_ab` = fade down, `ruhe_hoch` / `ruhe_tief` = steady high / low, `senden` / `pause` / `senden_wieder` = sender sends / pauses / sends again). `Uebergang` = transition. |
| `Light write: type=.. values=..` | log line of the old head of the component for every light change |
| `runtime_stats` lines `name: count=.., avg=.., max=.., total=..` | ESPHome runtime statistics per component, every 5 s: calls, mean and longest duration of a call, total time |
| `SENDER: Kanal 30 = 77, Kanal 31 = 20` | T3, T5, T6: the values that the sender writes (slot 30, slot 31) |
| `RX: Kanal 30 = .., Kanal 31 = .., Kanal 1-13 Summe 0` | T3, T5: values that the receiver reads once per second, and the sum of slots 1 to 13 |
| `PUB: A30=.. B30=.. D31=.. PKT=..` | T3, T5: published samples of the three sensors and frames taken (totals since start) |
| `SENSOR name: value` | T3, T5: the value of a sensor after its filters changed |
| `T6: sek=.. pub=.. pkt=.. heap=.. minheap=.. rssi=..` | T6: per second, published samples (all sensors), frames taken, free heap, lowest free heap since start, WiFi signal |
| `T7: sek=.. p0=.. p1=.. p2=.. p3=.. falsch=.. v=.. fr=..` / `T8: ...` | T7, T8: per second, samples published by each sensor (`p0` to `p3`), wrong values, last value of each sensor (`-1` = none yet or timeout), frames taken (`fr`) |
| `TX: sek=.. gesendet=.. fehler=.. pause=.. slots=..` | T7, T8: per second, frames sent, send errors, pause state, slots per frame |
| `SENDER9: set_slot(30, n)` | T9: the lambda called `set_slot` |
| `SCHRITT n: k7=.. k30=.. k50=.. k60=..` | step n of the light/number test: expected values of slot 7, slot 30, slots 50-52, slots 60-63 |
| `WERTE: ... Kanaele N \| k7=.. ...` | values that the receiver sees on those slots; `Rahmen` = frames received so far |
| `T10TX: n30=.. n60=.. tx30=.. tx60=..` | T10 sender: state of the two number entities and the value in the send buffer of slots 30 and 60 |
| `T10RX: kanal=.. dyn=.. pub=.. k30=.. k60=..` | T10 receiver, once per second: selected channel of the `channel_id` sensor, its last value (`-2` = NaN, `-9` = none yet), publications of this sensor in the last second, values of the fixed sensors on slots 30 and 60 |
| `SCHRITT p1: N30 = v` / `p2: Kanal = v` | T10 step file: the script set the number N30 (phase 1) or the channel number (phase 2) to v; `HTTP 200` = accepted by the web server |
| `T10RX: ...` in the logs of T11 and T12 | the same line as for T10 above (the label of the line is the old name of the test) |
| `RDMTEST: ...` | RDM test, log of the console: discovery (`DISCOVERY gefunden=n dauer_ms=..`), the answers to `DEVICE_INFO`, `SW_LABEL`, `GET_0x8001` and so on (`typ` = type of the answer: `ACK`, `NACK`, `KEINE_ANTWORT` = no answer, `UNGUELTIG` = invalid), `SET_0x8001 ... uebersprungen` = SET skipped (category is not 0x0800), `QUEUED_MESSAGE wird gesendet` = the crash test request is sent now; `sek=.. rahmen=.. rdm_ok=.. rdm_fehler=..` once per second: seconds, DMX frames, successful and failed RDM requests |
| `T14RX: sek=.. kanalA=.. kanalB=.. dynA=.. dynB=.. k30=.. k60=.. uptime_ms=..` | RDM test, log of the responder, once per second: second counter and uptime since boot (both start again after a restart), the two selectable channels, the values of the two dynamic and the two fixed sensors |
