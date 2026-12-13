# Studio_Interface (P4-Net 2i2)

A 2-in / 2-out audio interface in the class of a Scarlett 2i2. It uses an ESP32-P4, TLV320ADC6140 ADCs with built-in gain (no mic preamp in v1, preamp-ready), a PCM5122 DAC, and an Ethernet link to the PC. The vocal effects chain runs on the P4 for about 1.6 ms of wet monitoring.

- Plan: [docs/plan.md](docs/plan.md)
- Phases and gates: [docs/phases.md](docs/phases.md)
- Task cards: [tasks/README.md](tasks/README.md), state in [tasks/task_state.json](tasks/task_state.json)

## Layout (filled in by the task cards)

| Path | Contents | Card |
| --- | --- | --- |
| `firmware/` | ESP-IDF 5.x application for the ESP32-P4 | T01, T03, T08, T17, T19, T21 |
| `lib/` | portable C11: drivers, DSP, P4N protocol (shared by firmware, host tests, PC, plugin) | T02, T07, T11–T16, T18 |
| `host/` | host-side unit tests (CMake + Unity) | T01 onward |
| `tools/` | Python measurement tools (EIN, loopback, capture) | T04, T05, T09 |
| `pc/` | Windows/Linux console client and ASIO driver | T20, T22 |
| `plugin/` | JUCE VST3 plugin, box and native modes | T24, T25 |
| `hardware/` | KiCad boards: ADC board, output + power board | T06, T10 |
| `docs/measurements/` | gate results G1–G6 with raw data | gate cards |

## GitHub Project board

`tools/create_issues.ps1` turns every task card into an issue (labels `phase-N`, `task-card`) and adds it to https://github.com/users/rageshskutty/projects/1 . Needs `gh auth refresh -s project` once.

## Start here

Phase 1, gate G1: measure the ADC6140's real EIN at 42 dB gain before committing to the full board. Cards T01–T06.
