# T14 — Dynamic EQ, 4 bands

- Phase: 3
- Kind: lib
- Depends on: T12, T13
- Status: open

## Goal

Each band = peak/shelf biquad whose gain is driven by a band-passed sidechain detector (Nova-style).

## Files

- lib/dsp/mod_dyneq.c
- host/test_dyneq.c

## Interface

```c
/* per band: type, f, q, static_gain_db, threshold_db, ratio, attack_ms, release_ms, range_db */
```

## Tests

- [ ] band below threshold behaves as static EQ (matches T12 within 1e-5)
- [ ] coefficient update at most once per block

## Acceptance

- [ ] cycles/sample <= 400 on P4
