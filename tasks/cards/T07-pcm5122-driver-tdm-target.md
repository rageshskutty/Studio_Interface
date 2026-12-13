# T07 — PCM5122 driver (TDM target)

- Phase: 2
- Kind: lib
- Depends on: T01
- Status: open

## Goal

Configure PCM5122 as a TDM/DSP-format target on slots 0-1, low-latency interpolation filter, digital volume.

## Files

- lib/pcm5122/pcm5122.h/.c, lib/pcm5122/pcm5122_regs.h (each constant cites the PCM512x datasheet page)
- host/test_pcm5122.c

## Interface

```c
int pcm5122_init(pcm5122_t *d, pcm5122_wr_fn wr, pcm5122_rd_fn rd, void *ctx, const pcm5122_cfg_t *cfg);
int pcm5122_set_volume_db(pcm5122_t *d, float db /* -103.5..+24, 0.5 dB steps */);
int pcm5122_mute(pcm5122_t *d, bool mute);
```

## Tests

- [ ] volume rounds to 0.5 dB steps; out-of-range clamps
- [ ] init write order matches datasheet power-up sequence

## Acceptance

- [ ] first step of the PR: confirm TDM slot-offset support in the register map; if absent, record it and switch to second-I2S-TX plan
