# T02 — ADC6140 driver (register table + config)

- Phase: 1
- Kind: lib
- Depends on: T01
- Status: open

## Goal

Portable driver that configures one TLV320ADC6140 over an abstract register bus: TDM target/controller role, slot map, input mode A/B, per-channel gain, low-latency filter, power.

## Files

- lib/adc6140/adc6140.h, lib/adc6140/adc6140.c
- lib/adc6140/adc6140_regs.h: register/page/bit definitions copied from datasheet SBAS992 section 8.6, each with a `/* SBAS992 p.N */` comment
- host/test_adc6140.c with a fake bus that records writes

## Interface

```c
typedef int (*adc6140_wr_fn)(void *ctx, uint8_t page, uint8_t reg, uint8_t val);
typedef int (*adc6140_rd_fn)(void *ctx, uint8_t page, uint8_t reg, uint8_t *val);

typedef enum { ADC6140_ROLE_CONTROLLER, ADC6140_ROLE_TARGET } adc6140_role_t;
typedef enum { ADC6140_MODE_A_SINGLE, ADC6140_MODE_B_SUM4 } adc6140_mode_t;
typedef enum { ADC6140_ZIN_2K5, ADC6140_ZIN_10K, ADC6140_ZIN_20K } adc6140_zin_t;

typedef struct {
    adc6140_role_t role;      /* controller generates BCLK/FSYNC from MCLK */
    uint32_t mclk_hz;         /* 24576000 */
    uint32_t fs_hz;           /* 48000 */
    uint8_t  first_slot;      /* chip #1: 0, chip #2: 4 */
    adc6140_mode_t mode;
    adc6140_zin_t zin;
    bool low_latency_filter;  /* true for monitoring */
    bool dre_enable;          /* default false until listening test */
} adc6140_cfg_t;

typedef struct { adc6140_wr_fn wr; adc6140_rd_fn rd; void *ctx; adc6140_cfg_t cfg; } adc6140_t;

int adc6140_init(adc6140_t *d, adc6140_wr_fn wr, adc6140_rd_fn rd, void *ctx, const adc6140_cfg_t *cfg);
int adc6140_set_gain_db(adc6140_t *d, uint8_t ch /*1..4*/, uint8_t gain_db /*0..42*/);
int adc6140_power(adc6140_t *d, bool on);
/* all return 0 on success, negative errno-style on error; gain > 42 or ch out of range -> -EINVAL */
```

## Tests

- [ ] init writes the documented power-up sequence in datasheet order (test checks the recorded write list)
- [ ] set_gain_db(ch, 43) returns -EINVAL and writes nothing
- [ ] mode B enables channel summing for all 4 channels; mode A leaves it off
- [ ] first_slot=4 places CH1..CH4 in slots 4..7

## Acceptance

- [ ] host tests pass
- [ ] every register constant carries its datasheet page comment

## Notes

Do not invent register values: if a field is not found in SBAS992, stop and list it as an open question in the PR.
