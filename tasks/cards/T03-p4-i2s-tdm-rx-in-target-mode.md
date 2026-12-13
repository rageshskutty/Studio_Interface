# T03 — P4 I2S TDM RX in target mode

- Phase: 1
- Kind: firmware
- Depends on: T01
- Status: open

## Goal

Receive 8 slots x 32 bit at 48 kHz from the external TDM bus (BCLK/FSYNC from ADC #1) into 32-frame blocks on core 1.

## Files

- firmware/main/audio_io.h, firmware/main/audio_io.c
- firmware/main/board_pins.h (all GPIO numbers in one place)

## Interface

```c
#define AUDIO_FS        48000
#define AUDIO_BLOCK     32
#define AUDIO_RX_SLOTS  8

typedef void (*audio_block_cb)(const int32_t *rx /*AUDIO_BLOCK*AUDIO_RX_SLOTS, interleaved*/,
                               int32_t *tx /*AUDIO_BLOCK*2*/, void *user);

esp_err_t audio_io_start(audio_block_cb cb, void *user);   /* pins task to core 1 */
void      audio_io_get_stats(uint32_t *blocks, uint32_t *overruns, uint32_t *underruns);
```

## Tests

- [ ] with no BCLK present, start returns ESP_OK and stats show 0 blocks (no crash)
- [ ] with ADC running: blocks increment at 1500/s +-1 over 60 s; overruns = 0

## Acceptance

- [ ] bench log in the PR showing 60 s of stats

## Notes

I2S role = slave/target for both RX and TX on the same BCLK/FSYNC pins. TX is used from T08.
