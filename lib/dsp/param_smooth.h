/* Linear parameter ramp: a new target is reached in exactly `ramp` samples. */
#ifndef PARAM_SMOOTH_H
#define PARAM_SMOOTH_H

typedef struct { float cur, target, step; int left, ramp; } param_smooth_t;

static inline void ps_init(param_smooth_t *p, float v, int ramp_samples)
{ p->cur = p->target = v; p->step = 0; p->left = 0; p->ramp = ramp_samples > 0 ? ramp_samples : 1; }

static inline void ps_set(param_smooth_t *p, float v)
{ p->target = v; p->left = p->ramp; p->step = (v - p->cur) / (float)p->ramp; }

static inline float ps_next(param_smooth_t *p)
{
    if (p->left > 0) { p->cur += p->step; if (--p->left == 0) p->cur = p->target; }
    return p->cur;
}
#endif
