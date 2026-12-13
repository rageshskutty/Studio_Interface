/* High-pass, static EQ and gain modules. */
#include "modules.h"
#include "biquad.h"
#include "param_smooth.h"
#include <string.h>

/* ---------- HPF ---------- */
typedef struct { float fs, f, q; biquad_coef_t c; biquad_state_t s; } hpf_t;
static size_t hpf_size(float fs) { (void)fs; return sizeof(hpf_t); }
static void hpf_design(hpf_t *h) { biquad_design(&h->c, BQ_HIGHPASS, h->fs, h->f, h->q, 0); }
static void hpf_init(void *st, float fs) { hpf_t *h = st; h->fs = fs; h->f = 80; h->q = 0.7071f; hpf_design(h); }
static void hpf_reset(void *st) { hpf_t *h = st; h->s = (biquad_state_t){0, 0}; }
static int hpf_set(void *st, uint16_t id, float v)
{
    hpf_t *h = st;
    if (id == HPF_FREQ) h->f = dsp_clampf(v, 10, 1000);
    else if (id == HPF_Q) h->q = dsp_clampf(v, 0.3f, 4);
    else return DSP_EINVAL;
    hpf_design(h);
    return 0;
}
static void hpf_process(void *st, float *b, int n) { hpf_t *h = st; biquad_process(&h->c, &h->s, b, n); }
const dsp_module_vt mod_hpf_vt = { "hpf", hpf_size, hpf_init, hpf_reset, hpf_set, hpf_process, NULL };

/* ---------- 5-band static EQ ---------- */
typedef struct { int type; float f, q, g; biquad_coef_t c; biquad_state_t s; } eq_band_t;
typedef struct { float fs; eq_band_t b[EQ_BANDS]; } eq_t;
static size_t eq_size(float fs) { (void)fs; return sizeof(eq_t); }
static void eq_design(eq_t *e, int i)
{
    eq_band_t *b = &e->b[i];
    biquad_design(&b->c, (biquad_type_t)b->type, e->fs, b->f, b->q, b->g);
}
static void eq_init(void *st, float fs)
{
    eq_t *e = st; e->fs = fs;
    static const float f0[EQ_BANDS] = { 100, 300, 1000, 3000, 10000 };
    for (int i = 0; i < EQ_BANDS; i++) { e->b[i] = (eq_band_t){ .type = BQ_PEAK, .f = f0[i], .q = 1.0f, .g = 0.0f }; eq_design(e, i); }
}
static void eq_reset(void *st) { eq_t *e = st; for (int i = 0; i < EQ_BANDS; i++) e->b[i].s = (biquad_state_t){0, 0}; }
static int eq_set(void *st, uint16_t id, float v)
{
    eq_t *e = st;
    int band = id / 4, f = id % 4;
    if (band >= EQ_BANDS) return DSP_EINVAL;
    eq_band_t *b = &e->b[band];
    switch (f) {
    case EQ_TYPE: { int t = (int)v; if (t < 0 || t >= BQ_TYPE_COUNT) return DSP_EINVAL; b->type = t; break; }
    case EQ_FREQ: b->f = dsp_clampf(v, 10, 22000); break;
    case EQ_Q:    b->q = dsp_clampf(v, 0.1f, 20); break;
    case EQ_GAIN: b->g = dsp_clampf(v, -24, 24); break;
    }
    eq_design(e, band);
    return 0;
}
static void eq_process(void *st, float *buf, int n)
{
    eq_t *e = st;
    for (int i = 0; i < EQ_BANDS; i++)
        if (e->b[i].type != BQ_BYPASS && !(e->b[i].type >= BQ_PEAK && e->b[i].g == 0.0f))
            biquad_process(&e->b[i].c, &e->b[i].s, buf, n);
}
const dsp_module_vt mod_eq_vt = { "eq", eq_size, eq_init, eq_reset, eq_set, eq_process, NULL };

/* ---------- gain ---------- */
typedef struct { param_smooth_t g; } gain_t;
static size_t gain_size(float fs) { (void)fs; return sizeof(gain_t); }
static void gain_init(void *st, float fs) { gain_t *g = st; ps_init(&g->g, 1.0f, (int)(0.005f * fs)); }
static void gain_reset(void *st) { (void)st; }
static int gain_set(void *st, uint16_t id, float v)
{
    if (id != GAIN_DB) return DSP_EINVAL;
    ps_set(&((gain_t *)st)->g, dsp_db2lin(dsp_clampf(v, -120, 24)));
    return 0;
}
static void gain_process(void *st, float *b, int n) { gain_t *g = st; for (int i = 0; i < n; i++) b[i] *= ps_next(&g->g); }
const dsp_module_vt mod_gain_vt = { "gain", gain_size, gain_init, gain_reset, gain_set, gain_process, NULL };
