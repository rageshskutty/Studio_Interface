/* Dynamic EQ: per band, a peak/shelf filter whose gain = static gain minus
 * gain reduction from a band-passed sidechain. Coefficients update once per block. */
#include "modules.h"
#include "biquad.h"
#include <math.h>

typedef struct {
    int type; float f, q, gain, thr, ratio, att_ms, rel_ms, range;
    float a_att, a_rel, env, gr, applied_gr;
    biquad_coef_t c, sc; biquad_state_t s, scs;
    int active;   /* 0 = bypass */
} dq_band_t;
typedef struct { float fs; dq_band_t b[DYNEQ_BANDS]; } dyneq_t;

static size_t dq_size(float fs) { (void)fs; return sizeof(dyneq_t); }
static void dq_design(dyneq_t *d, int i)
{
    dq_band_t *b = &d->b[i];
    biquad_design(&b->c, (biquad_type_t)b->type, d->fs, b->f, b->q, b->gain - b->applied_gr);
}
static void dq_coefs(dyneq_t *d, int i)
{
    dq_band_t *b = &d->b[i];
    biquad_design(&b->sc, BQ_BANDPASS, d->fs, b->f, b->q, 0);
    b->a_att = dsp_tc(b->att_ms * 1e-3f, d->fs);
    b->a_rel = dsp_tc(b->rel_ms * 1e-3f, d->fs);
    dq_design(d, i);
}
static void dq_init(void *st, float fs)
{
    dyneq_t *d = st; d->fs = fs;
    static const float f0[DYNEQ_BANDS] = { 200, 800, 3000, 8000 };
    for (int i = 0; i < DYNEQ_BANDS; i++) {
        d->b[i] = (dq_band_t){ .type = BQ_PEAK, .f = f0[i], .q = 1.0f, .gain = 0, .thr = 0, .ratio = 2,
                               .att_ms = 5, .rel_ms = 100, .range = 6, .active = 0 };
        dq_coefs(d, i);
    }
}
static void dq_reset(void *st)
{
    dyneq_t *d = st;
    for (int i = 0; i < DYNEQ_BANDS; i++) {
        dq_band_t *b = &d->b[i];
        b->s = b->scs = (biquad_state_t){0, 0}; b->env = b->gr = 0;
        if (b->applied_gr != 0) { b->applied_gr = 0; dq_design(d, i); }
    }
}
static int dq_set(void *st, uint16_t id, float v)
{
    dyneq_t *d = st;
    int band = id / DQ_FIELDS, f = id % DQ_FIELDS;
    if (band >= DYNEQ_BANDS) return DSP_EINVAL;
    dq_band_t *b = &d->b[band];
    switch (f) {
    case DQ_TYPE: { int t = (int)v;
        if (t != BQ_BYPASS && t != BQ_PEAK && t != BQ_LOWSHELF && t != BQ_HIGHSHELF) return DSP_EINVAL;
        b->type = t; b->active = t != BQ_BYPASS; break; }
    case DQ_FREQ: b->f = dsp_clampf(v, 20, 20000); break;
    case DQ_Q: b->q = dsp_clampf(v, 0.1f, 10); break;
    case DQ_GAIN: b->gain = dsp_clampf(v, -18, 18); break;
    case DQ_THRESH: b->thr = dsp_clampf(v, -60, 0); break;
    case DQ_RATIO: b->ratio = dsp_clampf(v, 1, 20); break;
    case DQ_ATTACK_MS: b->att_ms = dsp_clampf(v, 0.1f, 200); break;
    case DQ_RELEASE_MS: b->rel_ms = dsp_clampf(v, 5, 2000); break;
    case DQ_RANGE: b->range = dsp_clampf(v, 0, 18); break;
    default: return DSP_EINVAL;
    }
    dq_coefs(d, band);
    return 0;
}
static void dq_process(void *st, float *buf, int n)
{
    dyneq_t *d = st;
    for (int i = 0; i < DYNEQ_BANDS; i++) {
        dq_band_t *b = &d->b[i];
        if (!b->active) continue;
        /* sidechain from this band's input */
        float env = b->env;
        for (int k = 0; k < n; k++) {
            float sc = fabsf(biquad_tick(&b->sc, &b->scs, buf[k]));
            float a = sc > env ? b->a_att : b->a_rel;
            env = a * env + (1.0f - a) * sc;
        }
        b->env = env;
        float over = dsp_lin2db(env) - b->thr;
        float gr = over > 0 ? over * (1.0f - 1.0f / b->ratio) : 0.0f;
        if (gr > b->range) gr = b->range;
        /* update coefficients at most once per block, only when the change is audible */
        if (fabsf(gr - b->applied_gr) > 0.05f) { b->applied_gr = gr; dq_design(d, i); }
        b->gr = gr;
        biquad_process(&b->c, &b->s, buf, n);
    }
}
const dsp_module_vt mod_dyneq_vt = { "dyneq", dq_size, dq_init, dq_reset, dq_set, dq_process, NULL };
