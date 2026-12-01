# Test reports for the ESPHome DMX component (pull requests #22528 and #23521)

Pull request [#22528](https://github.com/esphome/esphome/pull/22528) was closed on 2026-11-29. Its author split it into [#23521](https://github.com/esphome/esphome/pull/23521) (send, receive, light, number, sensor) and [#23522](https://github.com/esphome/esphome/pull/23522) (RDM). I repeated my tests with #23521 the same evening. On 2026-11-30 the author pushed a new head, and I ran follow-up tests on it. In the evening of 2026-11-30 he pushed further commits, and I tested those as well. On 2026-12-01 I ran a test suite on the head `c9c49c89`, tested a new output platform of my own, and tested a fix for the crash in `esp_dmx` that the RDM test showed. The test series are listed with the newest first:

| Date | Test series | Component under test |
|---|---|---|
| 2026-12-01 | [Suite, output platform, esp_dmx fix](#tests-of-2026-12-01-suite-on-head-c9c49c89-output-platform-esp_dmx-fix) | #23521, head `c9c49c89`, branch `dmx-output`; #23522, head `cacef21a` with an `esp_dmx` patch |
| 2026-11-30, late evening | [RDM test](#rdm-test-of-pull-request-23522-2026-11-30) | #23522, head `cacef21a` (draft) |
| 2026-11-30, evening | [Evening follow-up tests](#evening-follow-up-tests-of-pull-request-23521-2026-11-30) | #23521, heads `f77a9662`, `c9f641b7` and `d6dae92e` |
| 2026-11-30 | [Follow-up tests](#follow-up-tests-of-pull-request-23521-2026-11-30) | #23521, heads `65ab3a4e` and `95ed3eb7` |
| 2026-11-29 | [Retest](#retest-of-pull-request-23521-2026-11-29) | #23521, head `65ab3a4e` |
| 2026-11-28 | [Report, sections 1 to 6](#1-summary) | #22528 |

Within the evening tests the subsections follow the order of time. Sections 1 to 6 are the report on #22528 from 2026-11-28 and are unchanged.

All numbers come from the logs in [`logs/`](logs/). The firmware that produced each log is listed in [`tests/README.md`](tests/README.md).

## Tests of 2026-12-01: suite on head c9c49c89, output platform, esp_dmx fix

On 2026-12-01 I made three kinds of tests. Part A runs the head `c9c49c89` of #23521 through a test suite that I wrote so that a new head can be checked with one command. Part B tests a new output platform (`output: platform: dmx`) that I propose as an addition to the component. Part C tests a fix for the crash in `esp_dmx` that the RDM test of #23522 showed (`GET QUEUED_MESSAGE`).

All runs use the same two boards as in the tests above (classic ESP32 DevKit, isolated RS-485 transceiver, one DMX cable, terminated at both ends). The first board is normally used for another purpose of mine. During all runs it carried a test sender, and no fixture or other DMX device was connected. The test senders write only slots from 30 upwards, and the receiver adds up slots 1 to 13 every second. The sum was 0 in every log. The state of the first board was saved before the runs and compared with the saved state afterwards, without differences.

### A. Test suite on head c9c49c89 of pull request #23521

**What was tested.** The head `c9c49c89` of branch `dmx-core` of #23521, installed directly from the commit. `esp_dmx` was at `bec2584e`, which is a different commit from the `56a9ba4e` of the earlier tests. This head has no RDM option.

**How.** The suite builds the test firmware from templates (one per stage, [`tests/suite_c9c49c89/`](tests/suite_c9c49c89/)), flashes it to the two boards, runs the stages one after the other, and writes an evaluation per stage. It also runs configuration cases and compile cases, which need no hardware. The step stages (k12, t10, k11, t13a, t13b) send a list of actions to the sender (a channel number or a value) and compare the last measured line of the receiver after each action with an expected value. I have not published the program `suite.py` itself. The templates, the logs and the two reports are published.

**Result: all 10 hardware stages passed.**

| Stage | What is checked | Measured |
|---|---|---|
| t1 | A light fade does not slow down the main loop | difference of the loop interval between fade and steady state 0.29 ms (limit 5 ms), no `wait_sent false`, 30.9 frames/s steady and 30.5 frames/s during the fade |
| t2 | `tx_interval: 1s` is kept during a fade | 0.99 frames/s steady, 0.79 frames/s during the fade |
| t9 | A hub in mode `tx` without light and number sends by itself | 30.8 frames/s (2,218 frames) |
| t8 | Signal pause with `timeout: 5s` | sensors show -1 after 5.3 s, the warning `DMX input timeout` twice, value 77 again 0.3 s after the pause |
| t8_aus | Signal pause without `timeout` | sensor stays 77, no warning |
| k12 | Channel never received, short frames only | 5 of 5 checks passed (NaN for a channel that was never received, 222 and 111 on channels 24 and 20 in 25-slot frames) |
| t10 | Number platform and `channel_id` | 18 of 18 checks passed (0 to 255 arrive, 256 and -1 are discarded, 12.5 becomes 12, channels 0, 513 and 1.5 give NaN) |
| k11 | Short frames after full frames | 5 of 5 checks passed (the last value is kept on channels 30 and 60) |
| t13a | Receiver on UART 2 | 2 of 2 checks passed |
| t13b | Sender on UART 2 | 4 of 4 checks passed |

All 34 single checks of the step stages passed. The 9 test firmwares were built at the first attempt. The 21 configuration cases (V1 to V12 with their variants, M1 to M5) and the 6 compile cases (K1 to K6) gave the expected result. The configuration cases are the same files as in [`tests/followup_validation_c9f641b7/`](tests/followup_validation_c9f641b7/). The guard on slots 1 to 13 reported 0 violations in 10 sender logs.

**Frame rate in t9.** `tx_interval` was 25 ms, which would give 40 frames/s. The receiver counted 30.8 frames/s. The main loop of ESPHome ran every 16.1 to 16.8 ms on both boards (measured). My reading of the code, which I did not check with a change, is that the hub tests `tx_interval` only once per pass of this loop. An interval of 25 ms then takes two passes, about 32 ms, which is 31 frames/s and agrees with the measurement. If this reading is right, it concerns the hub in general and not only this test.

**First evaluation and correction.** The first evaluation of the same logs (2026-12-01 14:56, [`tests/suite_c9c49c89_first-evaluation_de.md`](tests/suite_c9c49c89_first-evaluation_de.md)) showed 2 failed stages (k12, k11), 3 incomplete stages (t10, t13a, t13b) and 7 single checks that failed or had no data. The cause was in my suite and not in the component. Five checks found no measured line in their time window. At the start of k12, the evaluation compared the receiver value `-9` with NaN. `-9` is the start value of my receiver for "nothing published yet". The corrected evaluation treats it as "no value", which is what the expectation NaN means for a channel that was never received. At the start of k11, the check compared a value that belonged to the following step (222 instead of 77). I corrected the windows and the comparison and evaluated the same logs again (14:58, [`tests/suite_c9c49c89_report_de.md`](tests/suite_c9c49c89_report_de.md)). No hardware run was repeated. Both reports are kept, and the second one is the result shown above.

The logs are `logs/pr23521_suite_c9c49c89_*`. The files `lauf_<stage>_sender`, `_empfaenger` and `_schritte` are the raw logs, `auswertung_<stage>` is the evaluation per stage, `pruefen.json` holds the result of the configuration and compile cases, and `bau_*_esp_dmx_stand.txt` shows the `esp_dmx` version of each build. In `pruefen.json`, the field `fehlerzeile` of the compile cases contains the line `fatal error: bits/c++config.h: No such file or directory`. It is not an error of these builds: ESPHome prints it as an example in its warning about long paths on Windows, and the suite picked it up. All six compile cases ended with exit code 0 and the expected result. The suite now fills this field only for builds that fail.

### B. New output platform `output: platform: dmx`

**What was tested.** A platform `output: platform: dmx` that writes one slot of the DMX frame from a float output. With it, the standard ESPHome light and fan platforms and the settings `min_power`, `max_power`, `zero_means_zero` and `inverted` can drive DMX slots. The code is in the branch [`dmx-output`](https://github.com/RamsetTV/esphome/tree/dmx-output) of my fork. The difference to the head of the author is [`c9c49c89...dmx-output`](https://github.com/RamsetTV/esphome/compare/c9c49c89a77727ea38431ec2aa49f45fd5ffc888...dmx-output). The sender firmware [`nt15tx.yaml`](tests/output_platform_t15/nt15tx.yaml) uses this component. The receiver [`nt15rx.yaml`](tests/output_platform_t15/nt15rx.yaml) uses the unchanged component of head `c9c49c89`.

**Method.** One cycle of the sender has 301 steps and takes about 58 s: 20 fixed levels, a sweep of the levels k/255 for k = 0 to 255 (0.12 s per step), 20 random levels per output, and a light fade from 0 to 100 % in 5 s with a hold and a fade back. `tx_interval` is 25 ms. 13 outputs on slots 30 to 42 have different settings (for example `min_power: 0.1` with `max_power: 0.9`, `inverted`, `zero_means_zero`). A mono light, an RGB light, a CW/WW light, a light with colour temperature and a fan use slots 43 to 51. Two marker slots (52 and 53) carry the step number and the phase. At every change of the marker, the receiver logs a copy of the whole frame, so that the level written by the sender and the received byte come from the same frame. The expected byte is `lroundf(state * 255)` in `float`, with `state` computed as ESPHome does it (clamp, then `min_power` and `max_power`, then `inverted`). The capture took 200 s, which covers 3 cycles. The program that evaluates the logs is [`t15_auswerten.py`](tests/output_platform_t15/t15_auswerten.py).

**Result.**

| Item | Measured |
|---|---|
| Values compared (13 outputs) | 13,455 |
| Exactly as expected | 13,424 |
| One step above the model | 31 |
| Sweep on slot 30 | 256 of 256 byte values seen |
| Lights and fan, 3 cycles | Full: mono 255, RGB 255/255/255, CW 255 and WW 99, colour temperature brightness 255, fan 255. Off: all 0, except the colour temperature slot 49, which stays at 71. Fan at 40 % gives 102, at 100 % gives 255. All as expected in 3 of 3 cycles |
| Fades, 6 evaluated (3 up, 3 down) | 0 steps backwards, mono and RGB identical |

The 31 values one step above my model all lie on slot 31 (`min_power: 0.1`, `max_power: 0.9`). With real numbers, each of them would be exactly `n + 0.5`. For example, level 10/255 gives 0.8 · 10 + 25.5 = 33.5. I recomputed all 31 with the exact `float` values. All lie within 6.2e-7 of `n + 0.5`, 27 on or just above and 4 just below. The `float` rounding decides in this range, and the board sent the upper value every time. My model rounds each intermediate step separately and gave the lower value. I suspect, without having checked it, that the ESP computes `state * (max - min) + min` as a fused multiply-add with a single rounding. I therefore count these 31 values as correct within the `float` rounding, and the table shows them separately. My first note on this ([`tests/output_platform_t15_recheck_de.md`](tests/output_platform_t15_recheck_de.md)) said "exactly `n + 0.5`" and "the board rounds mathematically correctly". This was too strong, and the note was corrected in the same session.

**The automatic verdict is FAIL.** The first evaluation ([`logs/pr23521_output_t15_ausgabe_evaluation-first.txt`](logs/pr23521_output_t15_ausgabe_evaluation-first.txt)) ends with `VERDIKT T15 ausgabe: FAIL`. The evaluation that counts the 31 values separately ([`logs/pr23521_output_t15_ausgabe_evaluation.txt`](logs/pr23521_output_t15_ausgabe_evaluation.txt)) has 0 deviations and still ends with FAIL. The remaining reasons all concern the frame rate: a median of 19 frames/s instead of at least 30, a minimum of 11 frames/s instead of at least 20, 71 of 1,106 steps without a snapshot (6 %, limit 2 %), and no complete cycle (at least 299 of 301 steps required). These limits were assumptions of my test design. My receiver cannot reach them with either sender:

| Sender, same receiver | Median frames/s counted | Steps without snapshot |
|---|---|---|
| output platform (this test) | 19 | 71 of 1,106 |
| `dmx512` component (comparison below) | 13 | 51 of 1,421 |

The receiver of the author takes at most one frame per pass of the loop (`dmx_receive_num(..., 1)`), and the loop takes about 17 ms (17.2 ms mean in both runs). It therefore counts far fewer frames than are sent. This cause is my reading and is not verified. The values that were received are correct. The missing snapshots are steps of 0.12 s in the sweep, at about 19 received frames/s. The comparison therefore covers 1,035 of 1,106 steps. The effective send interval of about 32 ms instead of 25 ms is the one explained in part A. It comes from the hub of the author and not from the output platform.

**Comparison with `dmx512`.** [`nt15tx_dmx512.yaml`](tests/output_platform_t15/nt15tx_dmx512.yaml) sends the same steps with the component `andyboeh/esphome-dmx512` (commit `648f03c0`, `periodic_update: true`, `update_interval: 30`), without lights and fan. The output platform rounds and `dmx512` truncates, so they differ by at most one step. I compared the `dmx512` run with its truncation model `(uint16_t)(state * 65535) >> 8`: 0 deviations in 17,810 values, and 256 of 256 byte values in the sweep.

The logs are `logs/pr23521_output_t15_ausgabe_*` and `logs/pr23521_output_t15_dmx512_*`. The suffixes `_sender` and `_empfaenger` mark the raw logs, and `_evaluation` and `_evaluation-first` the evaluations.

### C. Fix for the crash on `GET QUEUED_MESSAGE` (esp_dmx#229)

**Cause and fix.** In the RDM test of #23522 (below), `GET QUEUED_MESSAGE` restarted the responder. My reading of the source is that the handler registers the request format of this parameter as `NULL`, reads one byte of request data with it, and `rdm_format_encode` then reads through the `NULL` pointer. The fix has two changes. The registration gets the format `"b$"` (one byte), and `rdm_read_pd` returns an error when a destination is given and the format is `NULL`, so that the responder answers with a NACK instead of crashing. The patch is [`fix_229.patch`](tests/esp_dmx_229_fix/fix_229.patch). The explanation is [`tests/esp_dmx_229_explanation_de.md`](tests/esp_dmx_229_explanation_de.md). It also lists all other places where a handler reads request data with a registered format, and none has the same problem. I did not confirm the cause with a debugger. The test below shows only that the restart is gone with the patch.

**What was tested.** The responder is the firmware [`nt14rx_fix.yaml`](tests/esp_dmx_229_fix/nt14rx_fix.yaml): head `cacef21a` of #23522 with RDM switched on, as in the RDM test below. `esp_dmx` came from a local copy with the patch, based on `bec2584e`. The controller is the RDM console of the RDM test ([`tests/rdm23522_console.yaml`](tests/rdm23522_console.yaml)). It sends `GET QUEUED_MESSAGE` with status type `0x02` after about 90 s and then every 40 s. Each of the two runs lasted about 5.5 min. The RDM test used `esp_dmx` at `56a9ba4e` and this test uses `bec2584e` with the patch, so the two series differ in this point. I did not run the unpatched `bec2584e` with this firmware.

**Result.**

| Setup | `GET QUEUED_MESSAGE` requests | Answers | Restarts of the responder |
|---|---|---|---|
| with the fix, run 1 and run 2 | 4 and 8 (12 in total) | 11 ACK (empty queue), 1 without answer | 0 |
| `esp_dmx` unchanged, run 3 of the RDM test | 4 | 0 (4 times `KEINE_ANTWORT`) | 4 |
| `queue_size_max = 0`, run 4 of the RDM test | 4 | 4 NACK `UNKNOWN_PID` | 0 |

Over runs 1 to 3 of the RDM test, the unchanged `esp_dmx` caused 13 restarts in 14 evaluable requests.

With the fix, the uptime counter of the responder rose without a reset in both runs, and the logs contain no `Guru Meditation`, `LoadProhibited` or `Backtrace`. The one request without an answer is the first request of run 1. The console logged it in the same millisecond as the step before it. I assume that the console did not wait for the answer. The responder did not restart. I did not investigate this request further.

Not tested: RDM controllers other than my own console, and status types other than `0x02`. The patch has not been reviewed by the author of `esp_dmx`. The component of the responder (`komponente_fix`, a local copy of the component at `cacef21a`) is not published here.

The logs are `logs/rdm23522_fix229_run1_*` and `logs/rdm23522_fix229_run2_*` with the suffixes `_console` and `_responder`. The RDM UID of the responder is replaced by `<uid>` and an address of the API client by `<ip>`. The logs without the fix are [`logs/rdm23522_run1_responder.txt`](logs/rdm23522_run1_responder.txt) to [`logs/rdm23522_run3_responder.txt`](logs/rdm23522_run3_responder.txt). The run with `queue_size_max = 0` is [`logs/rdm23522_run4_queue0_responder.txt`](logs/rdm23522_run4_queue0_responder.txt).

### Not covered by the tests of 2026-12-01

- The program `suite.py` is not published. The RDM stage of the suite was not run, because the head `c9c49c89` has no RDM option.
- The output platform was tested on the classic ESP32 with one hub on UART 1, and without the `dmx` light platform on the same hub.
- The frame loss of the receiver and the send interval of about 32 ms are observations. Their causes are not verified.
- The longest capture lasted 200 s. There was no long-term run.
- The comments in the new test files of this section are in German, unlike the comments in the files above.

### Where the results of 2026-12-01 were submitted

- Comment in #23521 with the split proposal, the output platform and the test of `c9c49c89`: https://github.com/esphome/esphome/pull/23521#issuecomment-7314006604
- Comment in #23522 with the cause of the crash on `GET QUEUED_MESSAGE` and the fix: https://github.com/esphome/esphome/pull/23522#issuecomment-7314544069
- Output platform as a pull request into the branch `dmx-core` of the author: https://github.com/KoenBreeman/ESPHome_fork/pull/1
- Documentation of the output platform as a pull request into the docs branch of the author: https://github.com/KoenBreeman/ESPHome_doc_fork/pull/1
- `esp_dmx` fix as a pull request into the fork of the author that the component uses: https://github.com/KoenBreeman/esp_dmx/pull/2

The author decides whether he takes any of it. As of 2026-12-01 none of these pull requests has been reviewed.

## RDM test of pull request #23522 (2026-11-30)

Pull request [#23522](https://github.com/esphome/esphome/pull/23522) adds RDM to the component `dmx`. At the time of the test it was a draft. I tested it on hardware with an RDM controller of my own on one board and the component as an RDM responder on the other board.

- Discovery, `DEVICE_INFO`, `SOFTWARE_VERSION_LABEL` and the manufacturer-specific PIDs `0x8001` to `0x8003` work. `SET 0x8001` changes the channel of a sensor at run time.
- DMX reception is not disturbed while RDM runs. The fixed sensors showed 77 and 120 all the time.
- A `GET QUEUED_MESSAGE` request restarts the responder in 13 of 14 evaluable cases. The cause is in `esp_dmx`, see below. Setting `config.queue_size_max = 0` in the component avoids the restart in my test.
- Open point: about half of my `DEVICE_INFO` requests received an empty answer. I do not know yet whether the cause is my controller or the responder.

### What was tested

| Item | Value |
|---|---|
| Responder | ESPHome installed from pull request #23522 at head `cacef21a` (draft), ESPHome 2026.12.0-dev, `dmx` from the core of this installation, `esp_dmx` at commit `56a9ba4e`. Mode `rx`, `rdm: true`, `rts_pin: 4`. Two template numbers (30 and 60 at start) select the channels of two sensors with `channel_id`. Fixed sensors on slots 30 and 60. The component offers the manufacturer-specific PIDs `0x8001` to `0x8004` for these entities. |
| Controller ("console") | My own firmware. It uses the RDM controller functions of `esp_dmx` at `56a9ba4e`. The component of #23521 is included only as the driver and sends nothing itself. A separate task sends one DMX frame every 30 ms (slot 30 = 77, slot 60 = 120) and one RDM step between two frames. |
| Hardware | the same two boards as in the tests above, one DMX cable, terminated at both ends |
| Requests of the console | discovery every 20 s. For each UID found: `DEVICE_INFO`, `SOFTWARE_VERSION_LABEL`, `GET` of `0x8001`, `0x8002` and `0x8003`, `SET 0x8001` (alternating 40 and 41, unicast only and only to a device of product category `0x0800`), and a control `GET 0x8001`. `GET QUEUED_MESSAGE` (PID `0x0020`, status type `0x02`) after a start delay and then about every 40 s. |
| Safety rule of the console | every request passes one function that blocks everything except `GET` and `SET 0x8001` to a single unicast UID. No request was blocked in any run. |

| Run | Responder | Duration of the log capture |
|---|---|---|
| 1 | head `cacef21a` unchanged, `GET QUEUED_MESSAGE` after 90 s | about 5 min |
| 2 | like run 1, `GET QUEUED_MESSAGE` after about 150 s | about 5 min |
| 3 | like run 1, `GET QUEUED_MESSAGE` after about 3 min, full log | about 5.5 min |
| 4 | head `cacef21a` with `config.queue_size_max = 0` ([`tests/rdm23522_queue_size_0.patch`](tests/rdm23522_queue_size_0.patch)) | about 5.5 min |

In runs 1 and 2 the log level of the console hid most of the RDM output. These two logs therefore show only part of the lines (for example the lines of the `GET QUEUED_MESSAGE` requests), and the counts of restarts come from the log of the responder. Runs 3 and 4 contain the full output. The firmware is [`tests/rdm23522_console.yaml`](tests/rdm23522_console.yaml) with [`tests/rdm23522_console.h`](tests/rdm23522_console.h), [`tests/rdm23522_responder.yaml`](tests/rdm23522_responder.yaml) and [`tests/rdm23522_responder_queue0.yaml`](tests/rdm23522_responder_queue0.yaml). The logs are `logs/rdm23522_run1_*` to `logs/rdm23522_run4_queue0_*`, with the suffix `_console` for the controller and `_responder` for the responder. In the logs, the RDM UID of the responder is replaced by `<uid>`. The log lines are in German, as in the earlier logs.

### Discovery

In each of runs 3 and 4, 16 discovery passes took place. Every pass found exactly one responder and took about 1.5 s. The console sends no DMX frames during a pass. The one-second counts of the console show a mean of 30.9 frames/s (run 3) and 31.0 frames/s (run 4) and a minimum of 0 frames/s, which falls in such a pass.

### Device information

`DEVICE_INFO` returned this answer when it was complete: product category `0x0800`, footprint 0, DMX start address `0xFFFF`, model `0x0000`, software ID `0x00040100`. `SOFTWARE_VERSION_LABEL` returned the version text of `esp_dmx` with the build date (`4.1.0 Nov 30 2026`) in 10 of 16 requests in run 3 and in 14 of 16 requests in run 4. The other requests received an ACK without text.

### Manufacturer-specific PIDs and `SET`

| Request | Result |
|---|---|
| `GET 0x8001` (channel A) | 30 at the start of a run, later the value that had been set |
| `GET 0x8002` (channel B) | 60 |
| `GET 0x8003` (fixed sensor on slot 30, read only) | 30 |
| `SET 0x8001` = 40 or 41 | ACK. The template number in ESPHome follows (`kanalA` shows 40 or 41), and the dynamic sensor stops showing 77 and reads the new slot (the console writes only slots 22, 30 and 60, so the new slot carries 0). |
| `GET 0x8001` after the `SET` | the value that was set |

In run 3, one of the 16 `GET 0x8001` requests received no answer. Of the 7 `SET` commands, 6 were followed by a control read with the new value. In one case the answer to the `SET` was an empty ACK, and the control read returned the previous value. In run 4, all 8 `SET` commands were followed by a control read with the new value. There are fewer `SET` commands than discovery passes because the console sends `SET` only when the answer to `DEVICE_INFO` shows category `0x0800` (see the open point below).

**DMX reception during RDM.** The fixed sensors on slots 30 and 60 showed 77 and 120 in every log line of runs 3 and 4, also during discovery and `SET`.

### `GET QUEUED_MESSAGE` restarts the responder

| Run | Requests | Restarts of the responder |
|---|---|---|
| 1 | 6 | 6 |
| 2 | 5 | 3 of 4 evaluable (the first request caused no restart, the capture ended during the fifth) |
| 3 | 4 | 4 |

A restart shows in the log of the responder in three ways: a gap of about 17 s, the second counter and the uptime start again from a small value, and the template numbers are back at their start values (30 and 60). The gap begins within about one second after the request of the console, and the console received no answer (`KEINE_ANTWORT`). In total this is 13 restarts in 14 evaluable requests.

My reading of the source is this. For `GET QUEUED_MESSAGE`, `src/rdm/responder/queue_status.c` in `esp_dmx` sets `.request.format = NULL`. Reading the request parameter data then calls `rdm_read_pd` and `rdm_format_encode` with a `NULL` format, which leads to a `NULL` access. This matches the issue [someweisguy/esp_dmx#229](https://github.com/someweisguy/esp_dmx/issues/229). The component uses `DMX_CONFIG_DEFAULT` with `queue_size_max` 32, so the request reaches this code. I did not run a debugger on the responder. The restart is the observation, the `NULL` access is my reading of the source.

### Workaround: `queue_size_max = 0`

In run 4 the component sets `config.queue_size_max = 0` ([`tests/rdm23522_queue_size_0.patch`](tests/rdm23522_queue_size_0.patch)). `GET QUEUED_MESSAGE` was then answered 4 times out of 4 with a NACK `UNKNOWN_PID`, and the responder did not restart. Everything else worked as before: 16 of 16 discovery passes, `DEVICE_INFO`, `GET` and `SET 0x8001`. The log of the responder shows no gap and no counter reset.

### Open point: empty answers to `DEVICE_INFO`

In run 3, 9 of 16 `DEVICE_INFO` requests were answered with an ACK of size 0 and category 0 (all fields 0), and in run 4 it was 8 of 16. In the other requests the answer was complete. The label request (see above) also received an empty ACK in some cases. Because of the safety rule, the console sends no `SET` after an empty answer. I do not know whether the cause is my controller code, the timing of the console, or the responder. I report it as an open point and not as an error of the pull request.

### Not covered by the RDM test

- `rdm: true` without `rts_pin`.
- Two responders on one line.
- A commercial lighting console or commercial RDM fixtures. The controller is my own firmware, and one responder was on the line in every run.
- RDM requests to the broadcast address and RDM `SET` commands other than `0x8001`. My console does not send them.
- Long-term runs. The runs lasted about 5 to 6 minutes.
- A debugger on the responder. The `NULL` access is my reading of the source.

## Evening follow-up tests of pull request #23521 (2026-11-30)

In the evening the author had pushed further commits. I tested them on the same two boards as in the follow-up tests below. The subsections follow the test series of the evening in the order of time. The first series repeats T2, T8 and T9 on a newer head. The second series contains the parts that no run had covered on hardware yet, including the new test T10. The third and fourth series test the head `c9f641b7` and the head `d6dae92e` together with a hub on UART2.

### Evening, head f77a9662

The base is the head `f77a9662` plus one correction patch of mine, [`tests/followup_f77a9662_corrections.patch`](tests/followup_f77a9662_corrections.patch). The patch makes these changes. It declares `publish_timeout_()` in `dmx.h`. The timeout publishes `NAN` instead of `-1`, sets the status warning of the hub while no input arrives, and logs `DMX input restored` when frames come back. `timeout: 0s` switches the timeout off. `esp_dmx` is pinned to the commit `56a9ba4e` instead of the branch name. The check of the UART number moves in front of `uart_is_driver_installed()`. I compiled the patch and ran it on the boards. I did not run clang-tidy on it.

| Item | Value |
|---|---|
| Component, unchanged | head `f77a9662` of branch `dmx-core` |
| Component, patched | `f77a9662` plus [`tests/followup_f77a9662_corrections.patch`](tests/followup_f77a9662_corrections.patch) |
| Software | ESPHome 2026.12.0-dev, ESP-IDF 6.1.1, esp_dmx at commit `56a9ba4e` (as in the follow-up tests below) |
| Hardware and method | as in the follow-up tests below. My receiver for T2 and T9 is `ir-rf-dmx-test12rx`. The sender of T8 is the one of T8 in the follow-up tests below. |

| Test | Question | Duration of the log capture |
|---|---|---|
| Build | Does the unchanged head compile? | not applicable |
| T9 again | Does a hub in mode `tx` without light and number platform send now? | 60 s |
| T2 again | Is `tx_interval: 1s` still kept during a transition? | 130 s |
| T8 again | What do the sensors show when the signal disappears, with the new timeout? | 170 s per run, 2 runs |

**The unchanged head does not compile.** `publish_timeout_()` is defined and called in `dmx.cpp`, but it is not declared in `dmx.h`. The compiler reports:

```
dmx.cpp:104:13: error: 'class esphome::dmx::DMXComponent' has no member named 'publish_timeout_'
```

The relevant lines of the build log are in [`logs/pr23521_followup_f77a9662_build-error.txt`](logs/pr23521_followup_f77a9662_build-error.txt). The firmware is [`tests/followup_t8_rx_f77a9662_unpatched.yaml`](tests/followup_t8_rx_f77a9662_unpatched.yaml). One line in the `protected:` section of `dmx.h` fixes it: `void publish_timeout_();`

**T9 again: the hub in mode `tx` now sends.** The firmware is the one of T9 in the follow-up tests below with the patched component ([`tests/followup_t9_tx_patched.yaml`](tests/followup_t9_tx_patched.yaml)). The lambda called `set_slot(30, x)` 72 times in 72 s. My receiver counted 2,228 frames in this time, which is 30.93 frames/s, against 0 before. All 71 report lines of the receiver showed a signal.

**T2 again: `tx_interval` is kept.** A light with `tx_interval: 1s` ([`tests/followup_t2_tx_patched.yaml`](tests/followup_t2_tx_patched.yaml)), same cycle as in T2 of the follow-up tests below:

| Phase | Frames/s |
|---|---|
| fade up | 1.00 |
| steady (high) | 0.97 |
| fade down | 1.02 |
| steady (low) | 1.00 |
| all steady phases | 0.99 |
| all fade phases | 1.01 |

My receiver logged `DMX signal lost` 18 times in this run. This is again the message of my receiver component at one frame per second, not of the component under test.

**T8 again: the built-in timeout.** The sender transmits for 30 s, pauses for 20 s and transmits again, as in T8 of the follow-up tests below. The receiver ([`tests/followup_t8_rx_patched.yaml`](tests/followup_t8_rx_patched.yaml)) uses the default `timeout` of 5 s on the hub. In the second run the hub has `timeout: 0s` ([`tests/followup_t8_rx_patched_timeout_off.yaml`](tests/followup_t8_rx_patched_timeout_off.yaml)).

| | Default timeout (5 s) | `timeout: 0s` |
|---|---|---|
| Sensors after the signal stops | NaN after 5.2 s | keep the last value (77) |
| Log message | `[W][dmx]: No DMX input for 5000 ms` | none |
| After the signal comes back | `[I][dmx]: DMX input restored` after 0.2 s, slot 30 back at 77 | slot 30 back at 77 after 0.1 s |

In the first run the log contains the warning 3 times and the restore message 2 times. The third pause was still running when the log capture ended.

### Evening, untested parts

In this series I tested the parts of the component that no run had covered on hardware yet: the number platform, the sensor with `channel_id`, the validation of the configuration, and builds for other chips. The base is the same as above (`f77a9662` plus the correction patch). Test T10 uses two boards. The sender has a number platform on slots 30 and 60 ([`tests/followup_t10_tx_number.yaml`](tests/followup_t10_tx_number.yaml)). The receiver has fixed sensors on slots 30 and 60 and one sensor whose channel is set at run time by a template number (`channel_id`, [`tests/followup_t10_rx_channel_id.yaml`](tests/followup_t10_rx_channel_id.yaml)). A script set the values through the web server of the boards. The steps with their time stamps are in [`logs/pr23521_followup_t10_number-sensor_steps.txt`](logs/pr23521_followup_t10_number-sensor_steps.txt).

**Number platform (sending).**

| Step | Result |
|---|---|
| N30 = 77, N60 = 120 | slots 30 and 60 carry 77 and 120 |
| N30 = 255, then 0 | slot 30 carries 255, then 0 |
| N30 = 256 | rejected by the number component (`'N30': 256.000000 > max 255.000000`), slot 30 keeps its value |
| N30 = -1 | rejected (`'N30': -1.000000 < min 0.000000`), slot 30 keeps its value |
| N30 = 12.5 through the API | accepted and shown as 12.5, but the frame carries 12 |

The last case happens because `set_slot()` receives the float and it is cut to `uint8_t`. The web interface uses a step of 1, so this can only happen through the API.

**Sensor with `channel_id` (receiving).** Switching the template number from 30 to 60, to 31 and back to 30 changes the sensor value within the next second. When the number is set to 0, 513 or 1.5, the sensor stops publishing, but it keeps showing the value of the previous channel (120 from slot 60) for as long as the setting stays invalid. The built-in timeout does not catch this, because frames keep arriving.

I tested a fix that publishes NaN once when there is no valid channel ([`tests/followup_channel_invalid_nan.patch`](tests/followup_channel_invalid_nan.patch), firmware [`tests/followup_t10_rx_channel_id_fix.yaml`](tests/followup_t10_rx_channel_id_fix.yaml), logs `pr23521_followup_t10_channel-fix_*`). The condition `!std::isnan(ds.sensor->state)` makes sure that NaN is published once and not with every frame. The patch applies to `f77a9662` and on top of the correction patch.

| Step | Before | With the fix |
|---|---|---|
| channel 60 | 120 | 120 |
| channel 0, 513 or 1.5 | stays 120, no publish | NaN once, then no publish |
| back to channel 60 | 120 | 120 right away |

The author took this fix over in commit `f382b686`.

**Validation of the configuration.** I ran `esphome config` on 16 configurations (12 planned cases and 4 additional cases of mine) and compiled 4 more. The messages point to the correct line and are easy to understand, for example:

- number on an RX hub: `dmx number requires hub mode 'tx', not 'rx'.`
- `uart_num: 0` with the logger on UART0: `uart_num: 0 conflicts with the logger hardware UART. Choose a different uart_num, or set logger baud_rate: 0 / hardware_uart to a USB option.`
- `uart_num` taken by a `uart:` bus: `uart_num: 1 conflicts with an ESPHome uart: bus (ports assigned to uart: components: [1]).`
- `uart_num: 2` on ESP32-C3: `uart_num: 2 is not available on ESP32C3. Available UART numbers are 0-1.`

The component had no `MULTI_CONF` at that time. A second `dmx:` hub therefore failed with `expected a dictionary.`, and the check "already used by another dmx instance" could never trigger. The author added `MULTI_CONF` later. The `timeout` option under a sensor is rejected (`[timeout] is an invalid option for [sensor.dmx]`), because the option exists only on the hub. This matters for the example in the documentation. All cases, with the expected and the actual result, are in [`tests/followup_validation_report.md`](tests/followup_validation_report.md). The configurations are in [`tests/followup_validation/`](tests/followup_validation/), the logs are `logs/pr23521_followup_validation_*`.

**Other chips.** These builds compiled and were not run on hardware: ESP32-S3 (ESP-IDF), ESP32-C3 (ESP-IDF, `uart_num: 1`), ESP32 with the Arduino framework as receiver, and ESP32 with the Arduino framework as sender with a light. The compiler printed no warnings, and `esp_dmx` was built from `56a9ba4e` in every case. The memory figures are in the report file.

**`Ignoring invalid DMX packet size`.** The check of the component logged this warning 12 times across all my receive runs of the day, with sizes from 531 to 648 bytes. So `esp_dmx` reports sizes above 513 from time to time, and the check is needed. It did not cause wrong values. I did not look into the cause.

### Regression test of head c9f641b7

The author took over several of my suggestions and pushed the head `c9f641b7`. I installed ESPHome directly from this commit of the pull request (ESPHome 2026.12.0-dev). The firmware therefore uses the components `dmx` and `uart` from the core of that installation, without a local copy of the component. I built under Windows with ESP-IDF 6.1.1 (GCC 15.2.0). `esp_dmx` was built from `56a9ba4e`, the commit to which the branch reference of the component resolves. The tests are repeats of T9, T2, T1 and T8, then the tests of the number platform and of the sensor with `channel_id`, then a new test of short frames.

| Item | Value |
|---|---|
| Component | head `c9f641b7` of branch `dmx-core`. The firmware of T1 and T2 contains two additional lines, see the build result below. |
| Software | ESPHome 2026.12.0-dev installed from the pull request at `c9f641b7`, ESP-IDF 6.1.1, GCC 15.2.0, esp_dmx at commit `56a9ba4e` |
| Hardware and method | as in the follow-up tests below. My receiver for T1, T2 and T9 is `ir-rf-dmx-test12rx`. The sender of T8 is the one of T8 in the follow-up tests below. |
| Combined patch | [`tests/followup_c9f641b7_proposal.patch`](tests/followup_c9f641b7_proposal.patch), see the end of this subsection |

| Test | Question | Duration of the log capture |
|---|---|---|
| Build | Does every configuration build on this head? | not applicable |
| T9 | Does a hub in mode `tx` without light and number platform send? | 60 s |
| T2 | Is `tx_interval: 1s` kept during a transition? | 130 s |
| T1 | Is the main loop held up while lights fade? | 160 s |
| T8 | What do the sensors show when the signal disappears (built-in timeout of this head)? | 170 s |
| T11 A | Number platform and sensor with `channel_id`, as in the evening test above | about 150 s |
| T11 B | Sensors behind the end of a short frame (sender with 25 slots) | about 70 s |
| T12 | The same short frames with a fix for the fixed sensors | about 40 s (full frames) and 45 s (short frames) |

**Build: every configuration with `light: platform: dmx` fails to link under Windows.** The linker reports:

```
undefined reference to `vtable for esphome::dmx::DMXLightOutput'
```

The relevant lines are in [`logs/pr23521_followup_c9f641b7_build-error_light-tx.txt`](logs/pr23521_followup_c9f641b7_build-error_light-tx.txt) and [`logs/pr23521_followup_c9f641b7_build-error_light-fade.txt`](logs/pr23521_followup_c9f641b7_build-error_light-fade.txt). The firmware is [`tests/followup_c9f641b7_t2_tx_unchanged.yaml`](tests/followup_c9f641b7_t2_tx_unchanged.yaml). Configurations without a light build without problems. The cause is this. `dmx_light.cpp` and `dmx_light.h` start with `#ifdef USE_LIGHT` without including `esphome/core/defines.h` first. The object file `dmx_light.cpp.obj` is empty (1,296 bytes), although `defines.h` of the build folder defines `USE_LIGHT`. I think that the Linux CI does not show this, because ESPHome uses a precompiled header there that puts `defines.h` in front of every file. ESPHome switches the precompiled header off on Windows for GCC 15.0 to 15.2 (`esphome/build_helpers/pch.py`, `PCH_WINDOWS_CMAKE_OLD_GCC`), and the build log says so (`GCC 15.2.0 cannot load a precompiled header on Windows; compiling without it`). That the precompiled header explains the CI result is my reading of the source and was not tested on Linux. One line `#include "esphome/core/defines.h"` in front of `#ifdef USE_LIGHT` in each of the two files fixes the build. The firmware of T1 and T2 below therefore uses head `c9f641b7` plus these two lines ([`tests/followup_c9f641b7_t1_tx_fade_defines.yaml`](tests/followup_c9f641b7_t1_tx_fade_defines.yaml), [`tests/followup_c9f641b7_t2_tx_defines.yaml`](tests/followup_c9f641b7_t2_tx_defines.yaml)). All other firmware of this subsection uses the head unchanged.

The validation run on this head (see the end of this subsection) shows the same link error for the Arduino framework, for two hubs and for three lights. Each light also adds the warning `extra tokens at end of '#include' directive` (once per light), because `light.py` adds the line `#include "esphome/components/dmx/dmx_light.h";` with a semicolon to `main.cpp`.

**T9: the hub in mode `tx` sends.** The firmware is [`tests/followup_c9f641b7_t9_tx.yaml`](tests/followup_c9f641b7_t9_tx.yaml). My receiver counted 2,219 frames in 72 s, which is 30.82 frames/s. All 71 report lines of the receiver showed a signal.

**T2: `tx_interval` is kept.**

| Phase | Frames/s |
|---|---|
| fade up | 1.01 |
| steady (high) | 1.00 |
| fade down | 0.94 |
| steady (low) | 0.98 |
| all steady phases | 0.99 |
| all fade phases | 0.97 |

My receiver logged `DMX signal lost` 16 times in this run, which is the message of my receiver component at one frame per second.

**T1: the main loop is not held up.** Three lights (dimmer, RGB, RGBW) fade with a transition of 8 s in a cycle of 40 s, as in T1 of the follow-up tests below.

| Run | Mean interval fade | Mean interval steady | Difference | Longest interval |
|---|---|---|---|---|
| head `c9f641b7` plus two lines | 16.28 ms | 16.20 ms | +0.08 ms | 40.6 ms |

During a transition the `dmx` component needed 0.045 ms per call on average (longest call 1.43 ms), against 0.031 ms (0.51 ms) in the steady phases. The receiver counted 30.8 frames/s during transitions and 30.9 frames/s otherwise. The log contains no `Light write` line.

**T8: the built-in timeout of this head publishes `-1`.** The sender transmits for 30 s, pauses for 20 s and transmits again. The receiver is [`tests/followup_c9f641b7_t8_rx.yaml`](tests/followup_c9f641b7_t8_rx.yaml) with the default `timeout` of 5 s. The warning `[W][dmx]: DMX input timeout` appeared 5.0 s after the start of the pause. The sensors changed to `-1` (5.8 s after the start of the pause in the one-second count of my script). After the signal came back, slot 30 showed 77 again after 0.7 s. The log contains the warning 3 times and no message that the input is restored. The first attempt of this run stopped because the upload to the sending board was not confirmed, so the board kept its old firmware. The log in this repository is the second attempt.

**T11 A: number platform and `channel_id` sensor, as in the evening test above.** The firmware is [`tests/followup_c9f641b7_t11_tx_number.yaml`](tests/followup_c9f641b7_t11_tx_number.yaml) and [`tests/followup_c9f641b7_t11_rx_channel_id.yaml`](tests/followup_c9f641b7_t11_rx_channel_id.yaml). The results are the same as before. The values 77, 120, 255 and 0 arrive, 256 and -1 are rejected by the number component, and 12.5 through the API is shown as 12.5 and sent as 12. The fix that the author took over works: when the channel is set to 0, 513 or 1.5, the sensor publishes NaN once and then nothing, and after the setting returns to 60 it shows 120 right away. The receiver logged `Ignoring invalid DMX packet size` 2 times in this run (571 and 530 bytes).

**T11 B: sensors behind the end of a short frame.** My sender transmits frames of 25 slots (the firmware of T7 in the follow-up tests below) with slot 20 = 111 and slot 24 = 222. The receiver has two fixed sensors on slots 30 and 60 and the dynamic sensor. Before this part the two fixed sensors held 77 and 120 from the previous sender.

| Sensor | Slot | Result with 25-slot frames |
|---|---|---|
| dynamic | 24 | 222 |
| dynamic | 20 | 111 |
| dynamic | 60 or 30 (behind the end of the frame) | NaN once, then no publication |
| fixed | 30 | stays 77 |
| fixed | 60 | stays 120 |

The extension of the author in commit `f382b686` works for the dynamic sensor. The fixed sensors behave differently. They keep the old values 77 and 120 for as long as the short frames arrive. The same slot therefore shows "unknown" in the dynamic sensor and an outdated value in the fixed sensor.

**T12: fix for the fixed sensors.** I applied the same rule to the fixed sensors: if the slot lies behind the end of the frame, the sensor publishes NaN once (a change of `dmx.cpp` only, [`tests/followup_c9f641b7_proposal.patch`](tests/followup_c9f641b7_proposal.patch), firmware [`tests/followup_c9f641b7_t11_rx_channel_id_static_fix.yaml`](tests/followup_c9f641b7_t11_rx_channel_id_static_fix.yaml)). With full frames both fixed sensors show 77 and 120 as before. With the 25-slot frames both change to NaN, and the dynamic sensor still shows 222 and 111.

**Validation on this head.** I repeated the validation of the evening test above on `c9f641b7`: 21 configurations (the earlier 16 and 5 new cases for two hubs) and 6 builds. The report is [`tests/followup_validation_c9f641b7_report.md`](tests/followup_validation_c9f641b7_report.md), the configurations are in [`tests/followup_validation_c9f641b7/`](tests/followup_validation_c9f641b7/), and the logs are `logs/pr23521_followup_validation_c9_*`. In short:

- `MULTI_CONF` is active. A list of two hubs is accepted, and two hubs with the same `uart_num` are rejected with `uart_num: 1 is already used by another dmx instance.` The check that was unreachable before now works.
- With two hubs, the source line of that message points to the first hub, although the message belongs to the second one. The message does not say which hub already uses the number.
- A sensor without `dmx_id` on a configuration with two hubs fails with the standard ESPHome message `Too many candidates found for 'dmx_id'`.
- The builds for ESP32-S3, ESP32-C3 and ESP32 with Arduino as receiver succeed without compiler warnings. The three builds with a light (Arduino with light and number, two hubs, three lights) fail to link as described above.

**Combined patch.** [`tests/followup_c9f641b7_proposal.patch`](tests/followup_c9f641b7_proposal.patch) is the patch against `c9f641b7` with three changes: the two `defines.h` includes in the light files, NaN for fixed sensors behind the end of the frame, and the removal of the `add_global` line from `light.py` that causes the warning above. The older file [`tests/followup_c9f641b7_light_include.patch`](tests/followup_c9f641b7_light_include.patch) contains only the last change and is part of the combined patch. The combined patch builds without errors and without compiler warnings with a light ([`tests/followup_c9f641b7_t2_tx_defines.yaml`](tests/followup_c9f641b7_t2_tx_defines.yaml) with the combined patch instead of the two lines) and with the sensors of T12.

### Head d6dae92e and UART2

In commit `d6dae92e` the author took over the `defines.h` fix, the removal of the `add_global` line from `light.py`, and the pin of `esp_dmx` to the commit `56a9ba4e`. I also tested a point that does not depend on the head: a hub on `uart_num: 2`.

**Build of head d6dae92e.** I installed ESPHome from the pull request at `d6dae92e` (ESPHome 2026.12.0-dev) and built two configurations under Windows with ESP-IDF 6.1.1, without any local copy of the component. The first has a light with `tx_interval: 1s` ([`tests/followup_d6dae92e_t2_tx_light.yaml`](tests/followup_d6dae92e_t2_tx_light.yaml)). It is the configuration that did not link on `c9f641b7`. The second is the receiver with sensors and `channel_id` ([`tests/followup_d6dae92e_t11_rx_channel_id.yaml`](tests/followup_d6dae92e_t11_rx_channel_id.yaml)). Both build without errors. The build logs contain no compiler warning lines, and `esp_dmx` was built from `56a9ba4e`. The light configuration needs 798,982 bytes of flash (43.5 %) and 48,775 bytes of RAM (27.0 %). The receiver needs 788,174 bytes of flash (43.0 %) and 48,159 bytes of RAM (26.6 %). The summary is in [`logs/pr23521_followup_d6dae92e_build_summary.txt`](logs/pr23521_followup_d6dae92e_build_summary.txt). These two firmware images were only built. I did not run them on the boards.

**T13: a hub on UART2.** The issue [someweisguy/esp_dmx#228](https://github.com/someweisguy/esp_dmx/issues/228) reports a crash with `DMX_NUM_2`, because `#if DMX_NUM_MAX > 2` tests an enum constant. In the fork at `56a9ba4e`, my reading of the source is this. `src/dmx/hal/uart.c` already uses the `SOC_UART_*` macros. `src/dmx/hal/gpio.c` still contains `#if DMX_NUM_MAX > 2`. As a result the sniffer pin of port 2 starts as 0 instead of -1, which has no effect as long as the sniffer is not used. I tested this on the boards with head `c9f641b7` (core of the installation, `esp_dmx` at `56a9ba4e`, the same commit that `d6dae92e` pins). The hub uses `uart_num: 2` on the same pins as before (GPIO 17, 16 and 4). The other board uses `uart_num: 1`. The firmware is [`tests/followup_c9f641b7_t13_rx_uart2.yaml`](tests/followup_c9f641b7_t13_rx_uart2.yaml) and [`tests/followup_c9f641b7_t13_tx_uart2.yaml`](tests/followup_c9f641b7_t13_tx_uart2.yaml). The other side is the firmware of T11 ([`tests/followup_c9f641b7_t11_tx_number.yaml`](tests/followup_c9f641b7_t11_tx_number.yaml) and [`tests/followup_c9f641b7_t11_rx_channel_id.yaml`](tests/followup_c9f641b7_t11_rx_channel_id.yaml)). A script set the numbers through the web server. The steps are in the files `logs/pr23521_followup_c9f641b7_t13*_steps.txt`.

| Part | Sender | Receiver | Values set | Result |
|---|---|---|---|---|
| A | UART 1 | UART 2 | slot 30 = 77, slot 60 = 120, then slot 30 = 33 | the receiver shows 77 and 120, then 33 |
| B | UART 2 | UART 1 | slot 30 = 55, slot 60 = 66, then slot 30 = 222 | the receiver shows 55 and 66, then 222 |

In both parts the dynamic sensor and the fixed sensors showed the same values, and the sender reported the values in its send buffer. There was no crash and no restart in the logs. The receiver logged `Ignoring invalid DMX packet size` 2 times in part B (518 and 658 bytes). A hub on UART2 works in both directions on my boards. I did not use the sniffer, and I did not test UART2 together with a second hub.

### Not covered by the evening tests

- Number platform, `channel_id` and short frames were tested only with values from the web interface and the API and with my own sender on my own boards. No console and no fixture was connected.
- The builds for ESP32-S3, ESP32-C3 and the Arduino framework were not run on hardware.
- clang-tidy was not run on any of my patches.
- Two hubs on one board (`MULTI_CONF`) were only validated and compiled for a receiver and a sender, not run on hardware. A single hub on UART2 was tested on hardware (T13), but without the sniffer and not together with a second hub.
- The firmware built on head `d6dae92e` was not run on the boards.
- The link error was seen only under Windows with GCC 15.2. I did not build on Linux.
- T12 was tested only with the 25-slot sender and with full frames.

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

- The tests of 2026-12-01 (suite, output platform, `esp_dmx` fix) were prepared, run and evaluated with AI assistance as well, and so were the programs in `tests/suite_c9c49c89/`, `tests/output_platform_t15/` and the patch `tests/esp_dmx_229_fix/fix_229.patch`. The runs were automated, and they ran on my own two boards. I set up the boards and the wiring beforehand.

## 8. Contents of this repository

- [`components/dmx512_rx/`](components/dmx512_rx/) – my receive component
- [`tests/`](tests/) – all test configurations and check programs (senders, receivers, sample checker). The files ending in `_pr23521` and `ir-rf-dmx-test5_wifi.yaml` belong to the retest. The files starting with `followup_`, `dmx_nachtest.h` and `dmx_nachtest2.h` belong to the follow-up tests, with the two diffs of T4b and T5. The evening tests of 2026-11-30 add the files `followup_*_patched*.yaml`, `followup_t10_*.yaml`, `followup_*.patch`, the report `followup_validation_report.md` and the folder `followup_validation/`. The regression test of head `c9f641b7` adds `followup_c9f641b7_*.yaml`, `followup_c9f641b7_proposal.patch`, `followup_validation_c9f641b7_report.md` and the folder `followup_validation_c9f641b7/`.
- The tests of 2026-12-01 add the folders [`tests/suite_c9c49c89/`](tests/suite_c9c49c89/) (templates of the suite), [`tests/output_platform_t15/`](tests/output_platform_t15/) (firmware and evaluation program for the output platform) and [`tests/esp_dmx_229_fix/`](tests/esp_dmx_229_fix/) (patch and responder firmware), the German reports `tests/suite_c9c49c89_*_de.md`, `tests/output_platform_t15_recheck_de.md` and `tests/esp_dmx_229_explanation_de.md`, and the logs `logs/pr23521_suite_c9c49c89_*`, `logs/pr23521_output_t15_*` and `logs/rdm23522_fix229_*`.
- [`pr22528_local_changes/`](pr22528_local_changes/) – the two diagnostic patches (used for #22528 only)
- [`logs/`](logs/) – the logs of all runs named above. The logs of the retest start with `pr23521_`, those of the follow-up tests with `pr23521_followup_`.

The comments in the files are in English. The log lines and identifiers are in German, as they were recorded. A glossary is at the end of [`tests/README.md`](tests/README.md).

**Warning:** The test senders write all slots, including slot 1. Do not run them while real DMX fixtures are connected to the line.

## Licence

See [`LICENSE`](LICENSE). The licence scheme is the same as in ESPHome (C++ files GPLv3, everything else MIT).

Author: RamsetTV
