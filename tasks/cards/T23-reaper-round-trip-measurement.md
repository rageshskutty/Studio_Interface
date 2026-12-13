# T23 — Reaper round-trip measurement

- Phase: 5
- Kind: tool
- Depends on: T22, T09
- Status: open

## Goal

Measure the real Reaper round trip through the box with a loopback cable, at 64 and 128 sample buffers.

## Files

- docs/measurements/G5.md

## Tests

- [ ] method reuses tools/loopback.py on a Reaper-rendered file

## Acceptance

- [ ] G5: <= 7 ms at 64 samples, 1 h no glitches; if failed, record the USB UAC2 fallback decision

## Notes

Gate G5 lives here.
