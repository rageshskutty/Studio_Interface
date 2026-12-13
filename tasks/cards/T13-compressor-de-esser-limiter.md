# T13 — Compressor, de-esser, limiter

- Phase: 3
- Kind: lib
- Depends on: T11, T12
- Status: open

## Goal

Feed-forward RMS/peak compressor with soft knee, sidechain-filtered de-esser, and a lookahead-free brickwall-style limiter for the monitor bus.

## Files

- lib/dsp/mod_comp.c, lib/dsp/mod_deess.c, lib/dsp/mod_limit.c
- host/test_dynamics.c

## Interface

```c
/* comp params: threshold_db, ratio, knee_db, attack_ms, release_ms, makeup_db, rms_mix (0=peak,1=rms) */
```

## Tests

- [ ] static curve: -40..0 dBFS sine steps match the theoretical curve within 0.2 dB after settling
- [ ] attack 10 ms: 63 % gain change reached at 10 ms +-1 ms

## Acceptance

- [ ] limiter output never exceeds -0.3 dBFS on a +12 dB overdrive test
