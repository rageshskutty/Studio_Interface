#include "chain.h"
#include <string.h>

#define ALIGN16(x) (((x) + 15u) & ~(size_t)15u)

size_t dsp_chain_arena_need(const dsp_module_vt *const *mods, int count, float fs)
{
    size_t need = 0;
    for (int i = 0; i < count; i++) need += ALIGN16(mods[i]->state_size(fs));
    return need + 16;
}

int dsp_chain_init(dsp_chain_t *c, const dsp_module_vt *const *mods, int count,
                   float fs, void *arena, size_t arena_bytes)
{
    if (!c || !mods || count < 0 || count > DSP_CHAIN_MAX_MODS || fs <= 0 || (!arena && count))
        return DSP_EINVAL;
    if (dsp_chain_arena_need(mods, count, fs) > arena_bytes) return DSP_ENOMEM;
    memset(c, 0, sizeof *c);
    uint8_t *p = (uint8_t *)ALIGN16((size_t)arena);
    for (int i = 0; i < count; i++) {
        c->mods[i] = mods[i];
        c->state[i] = p;
        size_t sz = mods[i]->state_size(fs);
        memset(p, 0, sz);
        mods[i]->init(p, fs);
        p += ALIGN16(sz);
    }
    c->count = count;
    c->fs = fs;
    return 0;
}

int dsp_chain_set(dsp_chain_t *c, int module_index, uint16_t param_id, float value)
{
    if (module_index < 0 || module_index >= c->count) return DSP_EINVAL;
    uint32_t h = atomic_load_explicit(&c->q_head, memory_order_relaxed);
    uint32_t t = atomic_load_explicit(&c->q_tail, memory_order_acquire);
    if (h - t >= DSP_CHAIN_QUEUE) { c->dropped++; return DSP_ENOMEM; }
    c->q[h & (DSP_CHAIN_QUEUE - 1)] = (dsp_param_msg_t){ (uint8_t)module_index, param_id, value };
    atomic_store_explicit(&c->q_head, h + 1, memory_order_release);
    return 0;
}

void dsp_chain_process(dsp_chain_t *c, float *buf, int n)
{
    uint32_t t = atomic_load_explicit(&c->q_tail, memory_order_relaxed);
    uint32_t h = atomic_load_explicit(&c->q_head, memory_order_acquire);
    while (t != h) {
        dsp_param_msg_t m = c->q[t & (DSP_CHAIN_QUEUE - 1)];
        c->mods[m.mod]->set_param(c->state[m.mod], m.id, m.value);
        t++;
    }
    atomic_store_explicit(&c->q_tail, t, memory_order_release);
    if (!c->cycle_fn) {
        for (int i = 0; i < c->count; i++) c->mods[i]->process(c->state[i], buf, n);
        return;
    }
    for (int i = 0; i < c->count; i++) {
        uint32_t t0 = c->cycle_fn();
        c->mods[i]->process(c->state[i], buf, n);
        uint32_t d = c->cycle_fn() - t0;
        c->cycles[i] += d;
        if (d > c->cycles_max[i]) c->cycles_max[i] = d;
    }
}

void dsp_chain_take_cycles(dsp_chain_t *c, uint32_t *sum, uint32_t *max)
{
    for (int i = 0; i < c->count; i++) {
        if (sum) sum[i] = c->cycles[i];
        if (max) max[i] = c->cycles_max[i];
        c->cycles[i] = 0; c->cycles_max[i] = 0;
    }
}

int dsp_chain_latency(const dsp_chain_t *c)
{
    int l = 0;
    for (int i = 0; i < c->count; i++) if (c->mods[i]->latency) l += c->mods[i]->latency(c->state[i]);
    return l;
}

void dsp_chain_reset(dsp_chain_t *c)
{
    for (int i = 0; i < c->count; i++) c->mods[i]->reset(c->state[i]);
}

void *dsp_chain_state(dsp_chain_t *c, int module_index)
{
    return (module_index >= 0 && module_index < c->count) ? c->state[module_index] : NULL;
}
