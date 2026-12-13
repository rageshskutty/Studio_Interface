# T15 — Saturation, 2x oversampled

- Phase: 3
- Kind: lib
- Depends on: T11
- Status: open

## Goal

Asymmetric tanh-family waveshaper with drive/mix/tone, 2x polyphase half-band oversampling.

## Files

- lib/dsp/mod_sat.c, lib/dsp/halfband.c
- host/test_sat.c

## Interface

```c
/* params: drive_db, asym (0..1), mix (0..1), tone_hz, out_db */
```

## Tests

- [ ] aliasing test: 10 kHz sine at +12 dB drive, aliased components below -80 dBFS
- [ ] mix=0 is bit-exact dry (delay-compensated)

## Acceptance

- [ ] latency in samples reported by the module and used by the chain
