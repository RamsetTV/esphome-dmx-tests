# Local changes to the `dmx` component of ESPHome PR #22528

The tests did **not** run on ESPHome `dev`. They used a local copy of the component from the pull request (diff downloaded on 2026-11-28, pull request last changed on 2026-11-27) as an external component on ESPHome 2026.11.1. The source code of the component is not included here. It belongs to the pull request.

## 1. Changes needed to build on ESPHome 2026.11.1

ESPHome 2026.11.1 does not provide `cg.slot_list` / `SlotList` yet. Only the following places were changed:

- `__init__.py`: the two `cg.slot_list(...)` registrations were replaced by two plain functions.
- `dmx.h`: the two `SLOT_LIST_REQUIRES(...)` lines were removed, and the two `SlotList<...>` members were replaced by `std::vector<...>`.

`dmx.cpp` (receive and send code) is unchanged. The test files expect this copy in `tests/components_commit/dmx`.

## 2. Diagnostic copies

Both patches apply to the copy described above.

| Patch | Used by | What it adds | Expected folder |
|---|---|---|---|
| `diag.patch` | `ir-rf-dmx-test7`, `ir-rf-dmx-test9b` | counters in `dmx.cpp` / `dmx.h`: calls of `dmx_receive`, packet sizes, error codes, interval between `loop()` calls | `tests/components_commit_diag/dmx` |
| `diag_wait-30-ticks.patch` | `ir-rf-dmx-test9c` | the same counters, and `dmx_receive` waits up to 30 ticks instead of 1 | `tests/components_commit_diag2/dmx` |

The patches change source files of ESPHome and are therefore under ESPHome's licence for C++ files (GPLv3).
