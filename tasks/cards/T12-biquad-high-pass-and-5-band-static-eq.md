# T12 — Biquad, high-pass and 5-band static EQ

- Phase: 3
- Kind: lib
- Depends on: T11
- Status: open

## Goal

RBJ cookbook biquads (TDF-II, float32), HPF module and static EQ module.

## Files

- lib/dsp/biquad.c/.h, lib/dsp/mod_hpf.c, lib/dsp/mod_eq.c
- tools/ref/eq_ref.py (scipy reference)
- host/test_eq.c + host/vectors/

## Interface

```c
void biquad_design(biquad_coef_t *c, biquad_type_t t, float fs, float f0, float q, float gain_db);
void biquad_process(const biquad_coef_t *c, biquad_state_t *s, float *buf, int n);
```

## Tests

- [ ] impulse response matches scipy reference within 1e-5 RMS for 20 test designs
- [ ] EQ module params: 5 x (type, f, q, gain)

## Acceptance

- [ ] cycles/sample on P4 recorded in docs/measurements/G3.md
