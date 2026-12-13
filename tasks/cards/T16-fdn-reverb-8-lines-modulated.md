# T16 — FDN reverb (8 lines, modulated)

- Phase: 3
- Kind: lib
- Depends on: T11
- Status: open

## Goal

Stereo-out 8-line feedback delay network, Householder matrix, per-line damping, slow LFO modulation, pre-delay. Delay memory from the arena, sized for internal SRAM.

## Files

- lib/dsp/mod_fdn.c
- host/test_fdn.c

## Interface

```c
/* params: predelay_ms, size (0..1), decay_s (RT60 at 1 kHz), damp_hz, mod_depth, mod_rate_hz, width, mix */
```

## Tests

- [ ] measured RT60 within 10 % of decay_s for 0.5, 1.5, 4 s
- [ ] state_size(48000) <= 160 KB

## Acceptance

- [ ] cycles/sample <= 1600 on P4; no denormals (FTZ set or DC offset trick)
