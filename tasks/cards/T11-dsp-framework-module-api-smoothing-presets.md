# T11 — DSP framework: module API, smoothing, presets

- Phase: 3
- Kind: lib
- Depends on: T01
- Status: open

## Goal

Common interface for all effect modules, parameter smoothing, and the JSON preset schema shared by box and plugin.

## Files

- lib/dsp/dsp_module.h, lib/dsp/chain.c/.h, lib/dsp/param_smooth.h
- schema/preset.schema.json
- host/test_chain.c

## Interface

```c
#define DSP_BLOCK 32
typedef struct {
    const char *name;
    size_t (*state_size)(float fs);
    void   (*init)(void *st, float fs);
    void   (*reset)(void *st);
    int    (*set_param)(void *st, uint16_t id, float value);   /* called from core 0, applied at next block */
    void   (*process)(void *st, float *buf, int n);            /* in place, mono, n <= DSP_BLOCK */
} dsp_module_vt;

typedef struct dsp_chain dsp_chain_t;
int  dsp_chain_init(dsp_chain_t *c, const dsp_module_vt *const *mods, int count, float fs, void *arena, size_t arena_bytes);
int  dsp_chain_set(dsp_chain_t *c, int module_index, uint16_t param_id, float value);  /* lock-free SPSC queue */
void dsp_chain_process(dsp_chain_t *c, float *buf, int n);
```

## Tests

- [ ] param change applied at block boundary with a 5 ms linear ramp (no zipper: max step < 1e-3 per sample)
- [ ] arena too small -> init returns -ENOMEM

## Acceptance

- [ ] no malloc in process path (checked by a host test hook)
