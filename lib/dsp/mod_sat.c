/* Saturation: 2x oversampling (linear-phase half-band FIR) + first-order
 * antiderivative anti-aliasing (ADAA) of tanh, asymmetric bias, tone low-pass,
 * DC blocker, dry path delayed by the module latency so mix=0 is bit-exact dry. */
#include "modules.h"
#include "biquad.h"
#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define HB_TAPS 31                  /* odd; latency = (HB_TAPS-1)/2 base-rate samples */
#define SAT_LAT ((HB_TAPS - 1) / 2)

typedef struct {
    float fs, drive_db, asym, mix, tone_hz, out_db;
    float drive, bias, sat_bias, out_lin;
    float h[HB_TAPS];               /* half-band coefficients (gain 2 for interpolation) */
    float up[HB_TAPS], dn[HB_TAPS]; /* delay lines at 2x rate */
    float dry[SAT_LAT + DSP_BLOCK];
    int   up_i, dn_i;
    float x1, F1;                   /* ADAA state */
    biquad_coef_t tone; biquad_state_t tone_s;
    float dc_x1, dc_y1, dc_r;
} sat_t;

static inline float logcosh(float x)
{
    float a = fabsf(x);
    return a + log1pf(expf(-2.0f * a)) - 0.69314718f;
}
static inline float adaa_tanh(sat_t *s, float x)
{
    float F = logcosh(x);
    float d = x - s->x1;
    float y = fabsf(d) > 1e-4f ? (F - s->F1) / d : tanhf(0.5f * (x + s->x1));
    s->x1 = x; s->F1 = F;
    return y;
}

static size_t sat_size(float fs) { (void)fs; return sizeof(sat_t); }
static void sat_coefs(sat_t *s)
{
    s->drive = dsp_db2lin(s->drive_db);
    s->bias = 0.5f * s->asym;
    s->sat_bias = tanhf(s->bias);
    s->out_lin = dsp_db2lin(s->out_db);
    biquad_design(&s->tone, BQ_LOWPASS, 2.0f * s->fs, s->tone_hz, 0.7071f, 0);
}
static void sat_init(void *st, float fs)
{
    sat_t *s = st; s->fs = fs;
    s->drive_db = 6; s->asym = 0.2f; s->mix = 1; s->tone_hz = 12000; s->out_db = 0;
    /* windowed-sinc half-band, cutoff fs/4 of the 2x rate, Blackman-Harris window */
    const int M = HB_TAPS - 1;
    for (int k = 0; k < HB_TAPS; k++) {
        int n = k - M / 2;
        double sinc = n == 0 ? 0.5 : sin(M_PI * n / 2.0) / (M_PI * n);
        double w = 0.35875 - 0.48829 * cos(2 * M_PI * k / M) + 0.14128 * cos(4 * M_PI * k / M) - 0.01168 * cos(6 * M_PI * k / M);
        s->h[k] = (float)(2.0 * sinc * w);
    }
    s->dc_r = 1.0f - (2.0f * (float)M_PI * 5.0f / (2.0f * fs));
    sat_coefs(s);
}
static void sat_reset(void *st)
{
    sat_t *s = st;
    memset(s->up, 0, sizeof s->up); memset(s->dn, 0, sizeof s->dn); memset(s->dry, 0, sizeof s->dry);
    s->x1 = 0; s->F1 = 0; s->tone_s = (biquad_state_t){0, 0}; s->dc_x1 = s->dc_y1 = 0;
}
static int sat_set(void *st, uint16_t id, float v)
{
    sat_t *s = st;
    switch (id) {
    case SAT_DRIVE: s->drive_db = dsp_clampf(v, 0, 36); break;
    case SAT_ASYM: s->asym = dsp_clampf(v, 0, 1); break;
    case SAT_MIX: s->mix = dsp_clampf(v, 0, 1); break;
    case SAT_TONE_HZ: s->tone_hz = dsp_clampf(v, 1000, 20000); break;
    case SAT_OUT: s->out_db = dsp_clampf(v, -24, 12); break;
    default: return DSP_EINVAL;
    }
    sat_coefs(s);
    return 0;
}
static inline float fir_push(const float *h, float *dl, int *idx, float x)
{
    /* dl is a linear history buffer (newest at index 0) — simple and fast enough for 31 taps */
    (void)idx;
    memmove(dl + 1, dl, sizeof(float) * (HB_TAPS - 1));
    dl[0] = x;
    float acc = 0;
    for (int k = 0; k < HB_TAPS; k++) acc += h[k] * dl[k];
    return acc;
}
static inline float shape(sat_t *s, float x)
{
    float y = adaa_tanh(s, s->drive * x + s->bias) - s->sat_bias;
    y = biquad_tick(&s->tone, &s->tone_s, y);
    /* DC blocker (even harmonics create DC) */
    float o = y - s->dc_x1 + s->dc_r * s->dc_y1;
    s->dc_x1 = y; s->dc_y1 = o;
    return o;
}
static void sat_process(void *st, float *b, int n)
{
    sat_t *s = st;
    /* dry delay line: dry[0..LAT) holds the tail of the previous block */
    memcpy(s->dry + SAT_LAT, b, sizeof(float) * (size_t)n);
    for (int i = 0; i < n; i++) {
        /* upsample: insert zero; the half-band (gain 2) interpolates */
        float u0 = fir_push(s->h, s->up, &s->up_i, b[i]);
        float u1 = fir_push(s->h, s->up, &s->up_i, 0.0f);
        float w0 = shape(s, u0), w1 = shape(s, u1);
        /* downsample: filter both, keep one (gain 0.5 since h has gain 2) */
        /* keep the even-phase output: y[2i] = x[i - SAT_LAT] exactly for a linear-phase pair */
        float wet = 0.5f * fir_push(s->h, s->dn, &s->dn_i, w0);
        fir_push(s->h, s->dn, &s->dn_i, w1);
        float dry = s->dry[i];
        b[i] = s->mix == 0.0f ? dry : (dry * (1.0f - s->mix) + wet * s->mix * s->out_lin);
    }
    memmove(s->dry, s->dry + n, sizeof(float) * SAT_LAT);
}
static int sat_latency(const void *st) { (void)st; return SAT_LAT; }
const dsp_module_vt mod_sat_vt = { "sat", sat_size, sat_init, sat_reset, sat_set, sat_process, sat_latency };
