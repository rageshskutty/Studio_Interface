# T25 — VST3 box mode (parameter sync)

- Phase: 6
- Kind: pc
- Depends on: T21, T24
- Status: open

## Goal

Box mode: plugin finds the box via mDNS, mirrors every parameter over WebSocket, passes audio through, shows box meters.

## Files

- plugin/Source/BoxLink.cpp/.h
- docs/measurements/G6.md

## Tests

- [ ] knob move reaches the box < 50 ms
- [ ] disconnect falls back to native mode without audio dropout

## Acceptance

- [ ] G6: native vs box output null <= -90 dB on the same preset and input file

## Notes

Gate G6 lives here.
