/* A mono effect chain: modules in order, states carved from one caller-owned arena.
 * dsp_chain_set() may be called from another thread/core (single producer);
 * requests are applied at the start of the next dsp_chain_process() call. */
#ifndef DSP_CHAIN_H
#define DSP_CHAIN_H
#include "dsp_module.h"
#include <stdatomic.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DSP_CHAIN_MAX_MODS 16
#define DSP_CHAIN_QUEUE    64   /* power of two */

typedef struct { uint8_t mod; uint16_t id; float value; } dsp_param_msg_t;

typedef struct dsp_chain {
    const dsp_module_vt *mods[DSP_CHAIN_MAX_MODS];
    void *state[DSP_CHAIN_MAX_MODS];
    int count;
    float fs;
    dsp_param_msg_t q[DSP_CHAIN_QUEUE];
    _Atomic uint32_t q_head, q_tail;   /* head: producer, tail: consumer */
    uint32_t dropped;                  /* queue-full count (producer side) */
    /* optional profiling (T17): if cycle_fn is set, cycles per module accumulate here */
    uint32_t (*cycle_fn)(void);
    uint32_t cycles[DSP_CHAIN_MAX_MODS];
    uint32_t cycles_max[DSP_CHAIN_MAX_MODS];
} dsp_chain_t;

/* Returns 0, DSP_EINVAL, or DSP_ENOMEM if the arena is too small. */
int  dsp_chain_init(dsp_chain_t *c, const dsp_module_vt *const *mods, int count,
                    float fs, void *arena, size_t arena_bytes);
size_t dsp_chain_arena_need(const dsp_module_vt *const *mods, int count, float fs);
int  dsp_chain_set(dsp_chain_t *c, int module_index, uint16_t param_id, float value);
void dsp_chain_process(dsp_chain_t *c, float *buf, int n);
int  dsp_chain_latency(const dsp_chain_t *c);
void dsp_chain_reset(dsp_chain_t *c);
/* Direct access to a module's state, e.g. for metering. */
void *dsp_chain_state(dsp_chain_t *c, int module_index);
/* Read and clear the per-module cycle counters. */
void dsp_chain_take_cycles(dsp_chain_t *c, uint32_t *sum, uint32_t *max);

#ifdef __cplusplus
}
#endif
#endif
