/* Compressor, de-esser and limiter. Gain computing and smoothing in dB. */
#include "modules.h"
#include "biquad.h"
#include <math.h>

/* Static curve: gain reduction in dB (>= 0) for level L dB (Giannoulis et al. 2012, soft knee). */
static inline float gr_curve(float L, float T, float R, float W)
{
    float over = L - T;
    if (2.0f * over < -W) return 0.0f;
    float k = 1.0f - 1.0f / R;
    if (W > 0.0f && 2.0f * fabsf(over) <= W) { float d = over + W * 0.5f; return k * d * d / (2.0f * W); }
    return k * over;
}

/* ---------- compressor ---------- */
typedef struct {
    float fs, thr, ratio, knee, att_ms, rel_ms, makeup, rms_mix;
    float a_att, a_rel, a_rms;      /* coefficients */
    float ms;                       /* mean square */
    float gr;                       /* smoothed gain reduction dB */
    float makeup_lin;
} comp_t;
static size_t comp_size(float fs) { (void)fs; return sizeof(comp_t); }
static void comp_coefs(comp_t *c)
{
    c->a_att = dsp_tc(c->att_ms * 1e-3f, c->fs);
    c->a_rel = dsp_tc(c->rel_ms * 1e-3f, c->fs);
    c->a_rms = dsp_tc(0.010f, c->fs);   /* 10 ms RMS window */
    c->makeup_lin = dsp_db2lin(c->makeup);
}
static void comp_init(void *st, float fs)
{
    comp_t *c = st; c->fs = fs; c->thr = -18; c->ratio = 3; c->knee = 6; c->att_ms = 10; c->rel_ms = 120;
    c->makeup = 0; c->rms_mix = 1; comp_coefs(c);
}
static void comp_reset(void *st) { comp_t *c = st; c->ms = 0; c->gr = 0; }
static int comp_set(void *st, uint16_t id, float v)
{
    comp_t *c = st;
    switch (id) {
    case COMP_THRESH: c->thr = dsp_clampf(v, -60, 0); break;
    case COMP_RATIO: c->ratio = dsp_clampf(v, 1, 50); break;
    case COMP_KNEE: c->knee = dsp_clampf(v, 0, 24); break;
    case COMP_ATTACK_MS: c->att_ms = dsp_clampf(v, 0.05f, 500); break;
    case COMP_RELEASE_MS: c->rel_ms = dsp_clampf(v, 5, 5000); break;
    case COMP_MAKEUP: c->makeup = dsp_clampf(v, -24, 24); break;
    case COMP_RMS_MIX: c->rms_mix = dsp_clampf(v, 0, 1); break;
    default: return DSP_EINVAL;
    }
    comp_coefs(c);
    return 0;
}
static void comp_process(void *st, float *b, int n)
{
    comp_t *c = st;
    float ms = c->ms, gr = c->gr;
    for (int i = 0; i < n; i++) {
        float x = b[i];
        ms = c->a_rms * ms + (1.0f - c->a_rms) * x * x;
        float pk_db = dsp_lin2db(fabsf(x));
        float rms_db = 10.0f * log10f(ms > 1e-30f ? ms : 1e-30f) + 3.0103f; /* sine-calibrated: RMS reads as peak */
        float L = c->rms_mix * rms_db + (1.0f - c->rms_mix) * pk_db;
        float target = gr_curve(L, c->thr, c->ratio, c->knee);
        float a = target > gr ? c->a_att : c->a_rel;
        gr = a * gr + (1.0f - a) * target;
        b[i] = x * dsp_db2lin(-gr) * c->makeup_lin;
    }
    c->ms = ms; c->gr = gr;
}
float mod_comp_gr_db(const void *st) { return ((const comp_t *)st)->gr; }
const dsp_module_vt mod_comp_vt = { "comp", comp_size, comp_init, comp_reset, comp_set, comp_process, NULL };

/* ---------- de-esser ---------- */
typedef struct {
    float fs, f, q, thr, ratio, range, att_ms, rel_ms;
    float a_att, a_rel, env, gr;
    biquad_coef_t c; biquad_state_t s;
} deess_t;
static size_t deess_size(float fs) { (void)fs; return sizeof(deess_t); }
static void deess_coefs(deess_t *d)
{
    biquad_design(&d->c, BQ_BANDPASS, d->fs, d->f, d->q, 0);
    d->a_att = dsp_tc(d->att_ms * 1e-3f, d->fs);
    d->a_rel = dsp_tc(d->rel_ms * 1e-3f, d->fs);
}
static void deess_init(void *st, float fs)
{
    deess_t *d = st; d->fs = fs; d->f = 6500; d->q = 1.5f; d->thr = -30; d->ratio = 4; d->range = 10;
    d->att_ms = 1; d->rel_ms = 60; deess_coefs(d);
}
static void deess_reset(void *st) { deess_t *d = st; d->env = 0; d->gr = 0; d->s = (biquad_state_t){0, 0}; }
static int deess_set(void *st, uint16_t id, float v)
{
    deess_t *d = st;
    switch (id) {
    case DEESS_FREQ: d->f = dsp_clampf(v, 2000, 16000); break;
    case DEESS_Q: d->q = dsp_clampf(v, 0.3f, 8); break;
    case DEESS_THRESH: d->thr = dsp_clampf(v, -60, 0); break;
    case DEESS_RATIO: d->ratio = dsp_clampf(v, 1, 20); break;
    case DEESS_RANGE: d->range = dsp_clampf(v, 0, 24); break;
    case DEESS_ATTACK_MS: d->att_ms = dsp_clampf(v, 0.05f, 50); break;
    case DEESS_RELEASE_MS: d->rel_ms = dsp_clampf(v, 5, 500); break;
    default: return DSP_EINVAL;
    }
    deess_coefs(d);
    return 0;
}
static void deess_process(void *st, float *b, int n)
{
    deess_t *d = st;
    for (int i = 0; i < n; i++) {
        float sc = fabsf(biquad_tick(&d->c, &d->s, b[i]));
        float a = sc > d->env ? d->a_att : d->a_rel;
        d->env = a * d->env + (1.0f - a) * sc;
        float target = dsp_clampf(gr_curve(dsp_lin2db(d->env), d->thr, d->ratio, 0), 0, d->range);
        d->gr = 0.5f * (d->gr + target);   /* light smoothing; envelope already smooth */
        b[i] *= dsp_db2lin(-d->gr);
    }
}
const dsp_module_vt mod_deess_vt = { "deess", deess_size, deess_init, deess_reset, deess_set, deess_process, NULL };

/* ---------- limiter ---------- */
typedef struct { float fs, ceil_lin, rel_ms, a_rel, g, in_lin; } lim_t;
static size_t lim_size(float fs) { (void)fs; return sizeof(lim_t); }
static void lim_init(void *st, float fs)
{
    lim_t *l = st; l->fs = fs; l->ceil_lin = dsp_db2lin(-0.3f); l->rel_ms = 80;
    l->a_rel = dsp_tc(0.080f, fs); l->g = 1; l->in_lin = 1;
}
static void lim_reset(void *st) { ((lim_t *)st)->g = 1; }
static int lim_set(void *st, uint16_t id, float v)
{
    lim_t *l = st;
    switch (id) {
    case LIM_CEILING: l->ceil_lin = dsp_db2lin(dsp_clampf(v, -24, 0)); break;
    case LIM_RELEASE_MS: l->rel_ms = dsp_clampf(v, 5, 2000); l->a_rel = dsp_tc(l->rel_ms * 1e-3f, l->fs); break;
    case LIM_INPUT_DB: l->in_lin = dsp_db2lin(dsp_clampf(v, -24, 24)); break;
    default: return DSP_EINVAL;
    }
    return 0;
}
static void lim_process(void *st, float *b, int n)
{
    lim_t *l = st;
    float g = l->g;
    for (int i = 0; i < n; i++) {
        float x = b[i] * l->in_lin;
        float ax = fabsf(x);
        g = l->a_rel * g + (1.0f - l->a_rel);         /* release toward 1 */
        float need = ax > l->ceil_lin ? l->ceil_lin / ax : 1.0f;
        if (need < g) g = need;                         /* instant attack */
        float y = x * g;
        /* guard rounding: never exceed the ceiling */
        if (y > l->ceil_lin) y = l->ceil_lin; else if (y < -l->ceil_lin) y = -l->ceil_lin;
        b[i] = y;
    }
    l->g = g;
}
const dsp_module_vt mod_limit_vt = { "limit", lim_size, lim_init, lim_reset, lim_set, lim_process, NULL };
