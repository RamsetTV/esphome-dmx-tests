# Validation and compile runs of the `dmx` component on head c9f641b7 (pull request #23521, 2026-11-30, evening)

This is the English version of the report that my script produced. The configurations are in [`followup_validation_c9f641b7/`](followup_validation_c9f641b7/), the logs are in [`../logs/`](../logs/) (`pr23521_followup_validation_c9_*`). The earlier run on head `f77a9662` is described in [`followup_validation_report.md`](followup_validation_report.md).

Software: ESPHome 2026.12.0-dev installed from the pull request at this commit. The components `dmx` and `uart` come from the core of this installation, and the configurations contain no `external_components`. No firmware was uploaded. The WiFi values in the configurations are dummy values. `esphome config` and `esphome compile` ran from PowerShell with a short data folder and a short ESP-IDF path, because the build from Git Bash fails on Windows (see the earlier report). The compile runs started after the configuration runs had finished.

## Part 1: `esphome config`

| Case | Expected | Actual | Message (verbatim) |
|---|---|---|---|
| V1 RX, sensor on channel 30 | valid | valid (exit code 0) | - |
| V2 number on a hub in mode `rx` | error | error | `number.dmx: [source V2.yaml:18]` / `dmx number requires hub mode 'tx', not 'rx'.` |
| V3 sensor on a hub in mode `tx` | error | error | `sensor.dmx: [source V3.yaml:18]` / `dmx sensor requires hub mode 'rx', not 'tx'.` |
| V4 `uart_num: 0`, logger at its default | error | error | `dmx: [source V4.yaml:9]` / `uart_num: 0 conflicts with the logger hardware UART. Choose a different uart_num, or set logger baud_rate: 0 / hardware_uart to a USB option.` |
| V5 `uart_num: 0`, logger `baud_rate: 0` | valid | valid | - |
| V6 `uart:` bus (pins 25/26) + `dmx` with `uart_num: 1`, logger `baud_rate: 0` | valid | valid | - |
| V6b same as V6, logger at its default | error | error | `dmx: [source V6b.yaml:13]` / `uart_num: 1 conflicts with an ESPHome uart: bus (ports assigned to uart: components: [1]). Pick a free uart_num, or remove/reconfigure the conflicting uart: entry.` |
| V6c logger `baud_rate: 0`, `dmx` with `uart_num: 0` + `uart:` bus | error | error | `uart_num: 0 conflicts with an ESPHome uart: bus (ports assigned to uart: components: [0]). ...` (V6c.yaml:14) |
| V6d logger at its default + bus, `dmx` with `uart_num: 2` | valid | valid | - |
| V7 two hubs, same `uart_num` | error "already used" | error as expected | `dmx: [source V7.yaml:11]` / `uart_num: 1 is already used by another dmx instance.` |
| V8 `uart_num: 3` on `esp32dev` | error | error | `dmx: [source V8.yaml:10]` / `uart_num: 3 is not available on ESP32. Available UART numbers are 0-2.` |
| V9 ESP32-C3, `uart_num: 2` | error | error | `dmx: [source V9.yaml:10]` / `uart_num: 2 is not available on ESP32C3. Available UART numbers are 0-1.` |
| V9b ESP32-C3, `uart_num: 1` | valid | valid | - |
| V10 sensor with `timeout: 5s` | error | error | `sensor.dmx: [source V10.yaml:18]` / `[timeout] is an invalid option for [sensor.dmx]. Please check the indentation.` |
| V11 mode `tx` without `rts_pin` | warning, valid | warning, valid | `WARNING dmx: transmitter mode without rts_pin ? direction is controlled by the transceiver (OK for M5 Unit DMX; boards ...` (the dash is printed as `?` on the Windows console) |
| V12 `timeout: 0s` on the hub | valid | valid | - |
| M1 two hubs on UART 1 and 2, one sensor each, logger `baud_rate: 0` | valid | valid | - |
| M2 two hubs, both on UART 1 | error "already used" | error | `dmx: [source M2.yaml:11]` / `uart_num: 1 is already used by another dmx instance.` (see finding 2) |
| M3 two hubs, one on UART 0 with the logger active | logger error | error | `dmx: [source M3.yaml:10]` / `uart_num: 0 conflicts with the logger hardware UART. Choose a different uart_num, or set logger baud_rate: 0 / hardware_uart to a USB option.` |
| M4 hub in mode `rx` (UART 1, sensor) + hub in mode `tx` (UART 2, light + number) | valid | valid | - |
| M5 two hubs, sensor without `dmx_id` | ambiguity | error | `sensor.dmx: [source M5.yaml:24]` / `Too many candidates found for 'dmx_id' type 'dmx::DMXComponent' Some are 'bus', 'bus2'.` |

No case ended with a traceback.

## Part 2: `esphome compile`

| Case | Expected | Actual | Message / size |
|---|---|---|---|
| K1 ESP32-S3, ESP-IDF, RX + sensor | success | success (exit code 0) | flash 677,743 bytes (36.9 % of 1,835,008), RAM 105,471 bytes (30.9 %); no `warning:` lines; esp_dmx `56a9ba4e` |
| K2 ESP32-C3, ESP-IDF, RX, `uart_num: 1`, pins 5/6/7 | success | success (exit code 0) | flash 713,744 bytes (38.9 %), RAM 106,644 bytes (33.2 %); no `warning:` lines |
| K3 `esp32dev`, Arduino, RX | success | success (exit code 0) | flash 775,562 bytes (42.3 %), RAM 47,455 bytes (26.3 %); no `warning:` lines |
| K4 `esp32dev`, Arduino, TX with light and number | success | failed (exit code 1) at the link step | `undefined reference to 'vtable for esphome::dmx::DMXLightOutput'` / `collect2.exe: error: ld returned 1 exit status`; 1 warning: `main.cpp:33:46: warning: extra tokens at end of '#include' directive` |
| K5 (= M4) `esp32dev`, ESP-IDF, two hubs | success | failed (exit code 1) at the link step | the same undefined reference; 1 warning `extra tokens at end of '#include' directive` (`main.cpp:38`) |
| K6 `esp32dev`, ESP-IDF, TX with three lights (dimmer, RGB, RGBW) | success | failed (exit code 1) at the link step | the same undefined reference; 3 warnings `extra tokens at end of '#include' directive` (`main.cpp:28`, `33`, `38`) |

The warning appears once per light, also in the second hub of K5. In K1 to K3 (no light) it does not appear.

## Findings

1. `MULTI_CONF` is now active. A list of two hubs is accepted (M1, M4), and the check for a double use of a UART works (V7, M2: `uart_num: 1 is already used by another dmx instance.`). The check that was unreachable in the earlier run can now be reached. Evidence: `V7`, `M1`, `M2`, `M4`.
2. Line number for V7 and M2: `[source M2.yaml:11]` points to the first list entry (`- id: bus`, line 11), but the error belongs to the second hub (`- id: bus2`, line 17). In the printed block the message appears correctly under `bus2`, only the source line in the header is the one of the first entry. The message does not name the hub that already uses the number.
3. M5: Without `dmx_id` on a configuration with two hubs, ESPHome stops with its standard message `Too many candidates found for 'dmx_id' ...`. This is no crash, it is understandable, and the line is the sensor block.
4. V10: the hint "Please check the indentation" for `timeout` on a sensor is misleading, because the option belongs to the hub. This is the standard ESPHome text and cosmetic. V2 sets the path `dmx_id`, V3 does not (cosmetic, as in the earlier run).
5. The port logic of V4 to V6d, V8 and V9 is unchanged compared with the earlier run (the logger counts only with `baud_rate > 0`). The logger conflict is also found in M3.
6. Compile runs: K1 to K3 (only sensors, RX) succeed without `warning:` lines. K4, K5 and K6 (each with a `dmx` light) fail at the link step, see 7.
7. New in K4: a build with a `dmx` light fails to link (`undefined reference to 'vtable for esphome::dmx::DMXLightOutput'`). In the source, `dmx_light.cpp` starts with `#ifdef USE_LIGHT` before any header, and therefore before `esphome/core/defines.h`, is included. The object file `dmx_light.cpp.obj` is therefore empty (1,296 bytes, `nm` shows no symbols), although `defines.h` of the build folder contains `#define USE_LIGHT`. The empty object file is evidence. That the order of the includes is the cause is my conclusion from the source and the empty object. With one added line `#include "esphome/core/defines.h"` in front of `#ifdef USE_LIGHT` in `dmx_light.cpp` and `dmx_light.h`, the firmware with lights built and ran in the tests T1 and T2 (see the README). In addition, the generated `main.cpp` contains the line `#include "esphome/components/dmx/dmx_light.h";` with a semicolon, which produces the warning (once in K4).
8. K5 and K6 confirm 7. The link error occurs with both frameworks (Arduino in K4, ESP-IDF in K5 and K6), with one or two hubs and with one or three lights. A build with `light: platform: dmx` therefore did not succeed in any tested case on this head under Windows.
