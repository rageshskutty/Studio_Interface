# T24 — JUCE VST3 plugin, native mode

- Phase: 6
- Kind: pc
- Depends on: T11, T12, T13, T14, T15, T16
- Status: open

## Goal

VST3 plugin that links lib/dsp and runs the vocal chain on the PC, with the same parameter IDs and JSON presets as the box.

## Files

- plugin/ (JUCE CMake project)

## Tests

- [ ] offline render of a test file equals host-test output bit-exact (same float code path)

## Acceptance

- [ ] loads in Reaper on Windows; preset JSON from the box loads unchanged
