# T22 — Windows ASIO driver

- Phase: 5
- Kind: pc
- Depends on: T20
- Status: open

## Goal

ASIO driver DLL (Steinberg ASIO SDK, COM registration) exposing 4 inputs / 2 outputs, buffer 32/64/128, using the P4N client core from T20.

## Files

- pc/asio-driver/ (CMake, MSVC)
- pc/asio-driver/README.md (install/register steps)

## Interface

```
ASIO inputs : Mic 1 dry, Mic 2 dry, Wet L, Wet R
ASIO outputs: Main L, Main R
bufferSwitch driven by packet arrival; box is clock master (kAsioSupportsTimeInfo)
```

## Tests

- [ ] driver loads in Reaper, reports latencies = buffer + measured network allowance

## Acceptance

- [ ] no crash on cable unplug/replug; reconnects within 2 s

## Notes

ASIO SDK licence: free Steinberg developer licence; do not commit SDK sources, fetch them in the build.
