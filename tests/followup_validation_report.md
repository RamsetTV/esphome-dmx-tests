# Validation and compile runs of the `dmx` component (pull request #23521, 2026-11-30, evening)

This is the English version of the report that my script produced for the validation runs. The configurations are in [`followup_validation/`](followup_validation/), the logs are in [`../logs/`](../logs/) (`pr23521_followup_validation_*`).

Software: ESPHome 2026.12.0-dev, no firmware was uploaded and no device was reachable during these runs. The WiFi values in the configurations are dummy values.

- Part 1: the component of the author at head `f77a9662` (`../components_pr23521_f77a9662`), checked with `esphome config`.
- Part 2: the component at head `f77a9662` plus my correction patch (`../components_pr23521_f77a9662_patched`), compiled with `esphome compile`.
- The cases V6b, V6c, V6d and V9b are additional cases of mine.

## Part 1: validation

| Case | Expected | Actual | Message (verbatim) | Assessment |
|---|---|---|---|---|
| V1 RX, sensor on channel 30 | valid | valid (exit code 0) | - | ok |
| V2 number on a hub in mode `rx` | error | error | `number.dmx: [source V2.yaml:23]` / `dmx number requires hub mode 'tx', not 'rx'.` | clear; the line is the number block, which is correct |
| V3 sensor on a hub in mode `tx` | error | error | `sensor.dmx: [source V3.yaml:23]` / `dmx sensor requires hub mode 'rx', not 'tx'.` | clear, the line is correct. Unlike for number, no `[dmx_id]` path is set (cosmetic) |
| V4 `uart_num: 0`, logger at its default | error | error | `dmx: [source V4.yaml:14]` / `uart_num: 0 conflicts with the logger hardware UART. Choose a different uart_num, or set logger baud_rate: 0 / hardware_uart to a USB option.` | very good: points to the `dmx` block and names the remedy |
| V5 `uart_num: 0`, logger `baud_rate: 0` | valid | valid | - | ok |
| V6 `uart:` bus (pins 25/26, 9600 baud) + `dmx` with `uart_num: 1`, logger `baud_rate: 0` | to be checked | valid | - | correct: with the logger off, the `uart:` bus gets port 0. This matches `uart_component_esp_idf.cpp`, where the logger is skipped only when `baud_rate > 0`. The assumption "logger on UART0, buses from 1 on" holds only with an active logger |
| V6b same as V6, logger at its default | (additional) error | error | `dmx: [source V6b.yaml:18]` / `uart_num: 1 conflicts with an ESPHome uart: bus (ports assigned to uart: components: [1]). Pick a free uart_num, or remove/reconfigure the conflicting uart: entry.` | correct (the bus gets port 1 because the logger holds port 0) and clear |
| V6c logger `baud_rate: 0`, `dmx` with `uart_num: 0` + `uart:` bus | (additional) error | error | `uart_num: 0 conflicts with an ESPHome uart: bus (ports assigned to uart: components: [0])...` | correct |
| V6d logger at its default + bus, `dmx` with `uart_num: 2` | (additional) valid | valid | - | ok |
| V7 two `dmx` hubs with the same `uart_num` | error | error, but for another reason | `dmx: [source V7.yaml:16]` / `expected a dictionary.` | The component has no `MULTI_CONF`, so a list is rejected. The message does not explain that only one `dmx` hub is allowed. The check "already used by another dmx instance" in `_final_validate` can therefore not be reached (dead code) |
| V8 `uart_num: 3` on `esp32dev` | error | error | `dmx: [source V8.yaml:15]` / `uart_num: 3 is not available on ESP32. Available UART numbers are 0-2.` | very good |
| V9 ESP32-C3, `uart_num: 2` | error | error | `dmx: [source V9.yaml:15]` / `uart_num: 2 is not available on ESP32C3. Available UART numbers are 0-1.` | good. My first attempt with GPIO 17/16/4 failed earlier with pin errors (`This pin cannot be used on ESP32-C3s ... SPIQ`), so I changed the pins to 5/6/7. The log shows only the revised run |
| V9b ESP32-C3, `uart_num: 1` | (additional) valid | valid | - | ok |
| V10 sensor with `timeout: 5s` | error | error | `sensor.dmx: [source V10.yaml:23]` / `[timeout] is an invalid option for [sensor.dmx]. Please check the indentation.` | confirmed. The hint about the indentation is misleading here, because the option belongs to the hub. The line points to the correct block |
| V11 mode `tx` without `rts_pin` | warning, valid | warning, valid | `WARNING dmx: transmitter mode without rts_pin - direction is controlled by the transceiver (OK for M5 Unit DMX; boards with DE/RE should set rts_pin)` | as expected. On the Windows console the long dash is printed as `?` |
| V12 `timeout: 0s` on the hub | valid | valid | - | ok (the schema `positive_time_period_milliseconds` accepts 0) |

No case ended with a traceback.

## Part 2: compile runs (patched head)

| Case | Result | Size |
|---|---|---|
| K1 `esp32-s3-devkitc-1`, ESP-IDF, RX + sensor on channel 30 | success | flash 677,851 bytes (36.9 % of 1,835,008), RAM 105,471 bytes (30.9 %) |
| K2 `esp32-c3-devkitm-1`, ESP-IDF, RX, `uart_num: 1` (pins 5/6/7) | success | flash 713,866 bytes (38.9 %), RAM 106,644 bytes (33.2 %) |
| K3 `esp32dev`, Arduino, RX + sensor on channel 30 | success | flash 775,670 bytes (42.3 %), RAM 47,455 bytes (26.3 %) |
| K4 `esp32dev`, Arduino, TX + light (type `dimmer`, `first_channel: 1`) | success | flash 784,850 bytes (42.8 %), RAM 47,583 bytes (26.3 %) |

`esp_dmx` was built from commit `56a9ba4ef126f798a9a5bc9558796af416f3b03c` in all four cases (line `[2/33] esp_dmx (...)` in the logs). The compiler logs contain no `warning:` lines. Arduino builds with this development version of ESPHome. I did not build a control without `dmx`.

The first attempt failed for reasons unrelated to `dmx`. Building from Git Bash failed during the installation of ESP-IDF 6.1.1 (`ERROR: MSys/Mingw is not supported`), and long Windows paths caused further errors. I repeated the builds from PowerShell with `ESPHOME_ESP_IDF_PREFIX` pointing to a short path, and all four runs succeeded. The logs K1 to K4 are this second run. The failed attempts were overwritten. The warning "ESP-IDF tools path is too long" appears in K1 to K4 anyway, without consequences. The full compiler logs are not kept in this repository, only the summary files `pr23521_followup_validation_K*_summary.txt`.

## Findings

1. V7: Two `dmx` hubs are not possible at all (`expected a dictionary.`). The message does not explain this. The check "already used by another dmx instance" is therefore unreachable. Either `MULTI_CONF` is enabled (then the check works) or the check is removed. I do not know what the author wants, so I only report it.
2. V10: The error message for `timeout` on a sensor contains the generic hint "Please check the indentation", although the option belongs to the hub. This is cosmetic and the standard ESPHome text.
3. V2 and V3 are not consistent: V2 (number) sets the path `dmx_id`, V3 (sensor) and the light variant do not. Cosmetic only.
4. V6 and V6b: The logic of the port assignment agrees with the ESP-IDF UART code (the logger counts only with `baud_rate > 0`). No deviation. Note: the Python check assumes a setup in order, while the C++ runtime variant depends on the order of the setup (a static counter). I only checked this and did not test it on hardware.
5. No crashes, and all four compile cases succeeded.
