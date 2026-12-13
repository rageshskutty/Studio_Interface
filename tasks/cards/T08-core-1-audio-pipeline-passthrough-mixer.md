# T08 — Core-1 audio pipeline: passthrough + mixer

- Phase: 2
- Kind: firmware
- Depends on: T03, T07
- Status: open

## Goal

Block loop RX -> process -> TX on core 1 with a simple monitor mixer (dry mics to headphones). DSP chain hook left empty for phase 3.

## Files

- firmware/main/pipeline.c/.h
- lib/mixer/mixer.h/.c (portable)

## Interface

```c
typedef struct { float dry_gain[2]; float wet_gain[2]; float play_gain; float pan[2]; } mixer_cfg_t;
void mixer_process(const mixer_cfg_t *m, const float *dry /*2ch*/, const float *wet /*2ch*/,
                   const float *play /*2ch*/, float *out_hp /*2ch*/, float *out_line /*2ch*/, int n);
```

## Tests

- [ ] host test: unity gains pass input to output bit-exact in float
- [ ] firmware: 1 h run, 0 overruns

## Acceptance

- [ ] audible clean passthrough mic -> headphones
