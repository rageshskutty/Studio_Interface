/* 8-line feedback delay network reverb.
 * Householder feedback matrix, per-line gain from RT60, one-pole damping in the
 * loop, sine-modulated read positions, pre-delay. Delay memory lives in the
 * module state (sized for internal SRAM: about 148 KB at 48 kHz). */
#include "modules.h"
#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define FDN_N        8
#define FDN_MAX_MS   90.0f
#define FDN_PRE_MS   50.0f
#define FDN_MAX_FS   48000

#define LINE_LEN  (90 * FDN_MAX_FS / 1000 + 4)   /* FDN_MAX_MS */
#define PRE_LEN   (50 * FDN_MAX_FS / 1000 + 4)   /* FDN_PRE_MS */

static const float base_ms[FDN_N] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.1f, 59.3f, 67.9f, 73.3f };

typedef struct {
    float fs, predelay_ms, size, decay_s, damp_hz, mod_depth, mod_rate, width, mix;
    float len[FDN_N];               /* samples (float, before modulation) */
    float g[FDN_N];                 /* feedback gains */
    float damp_a;                   /* one-pole coefficient; 0 = no damping */
    float lp[FDN_N];                /* damping state */
    float phase[FDN_N], dphase;
    int   pre_len, pre_w;
    int   w;                        /* shared write index into all lines */
    float denorm;
    float pre[PRE_LEN];
    float line[FDN_N][LINE_LEN];
} fdn_t;

static size_t fdn_size(float fs) { (void)fs; return sizeof(fdn_t); }

static void fdn_coefs(fdn_t *f)
{
    float scale = 0.4f + 0.8f * f->size;   /* 0.4 .. 1.2 */
    /* damping one-pole; bypassed near Nyquist where it would only drain HF energy */
    f->damp_a = f->damp_hz >= 0.4f * f->fs ? 0.0f : expf(-2.0f * (float)M_PI * f->damp_hz / f->fs);
    /* the one-pole's loss at 1 kHz is compensated so decay_s is the RT60 at 1 kHz */
    float w = 2.0f * (float)M_PI * 1000.0f / f->fs, a = f->damp_a;
    float mag1k = (1.0f - a) / sqrtf(1.0f - 2.0f * a * cosf(w) + a * a);
    for (int i = 0; i < FDN_N; i++) {
        f->len[i] = floorf(base_ms[i] * scale * 1e-3f * f->fs + 0.5f);   /* integer: no interpolation loss at rest */
        /* -60 dB after decay_s: g = 10^(-3 * len / (fs * RT60)) */
        f->g[i] = powf(10.0f, -3.0f * f->len[i] / (f->fs * f->decay_s)) / mag1k;
    }
    f->dphase = 2.0f * (float)M_PI * f->mod_rate / f->fs;
    f->pre_len = (int)(f->predelay_ms * 1e-3f * f->fs);
    if (f->pre_len >= PRE_LEN) f->pre_len = PRE_LEN - 1;
}
static void fdn_init(void *st, float fs)
{
    fdn_t *f = st;
    f->fs = fs > FDN_MAX_FS ? FDN_MAX_FS : fs;
    f->predelay_ms = 20; f->size = 0.6f; f->decay_s = 1.8f; f->damp_hz = 7000;
    f->mod_depth = 0.3f; f->mod_rate = 0.4f; f->width = 1; f->mix = 1;
    for (int i = 0; i < FDN_N; i++) f->phase[i] = (float)i * 0.785398f;
    f->denorm = 1e-18f;
    fdn_coefs(f);
}
static void fdn_reset(void *st)
{
    fdn_t *f = st;
    memset(f->line, 0, sizeof f->line); memset(f->pre, 0, sizeof f->pre); memset(f->lp, 0, sizeof f->lp);
}
static int fdn_set(void *st, uint16_t id, float v)
{
    fdn_t *f = st;
    switch (id) {
    case FDN_PREDELAY_MS: f->predelay_ms = dsp_clampf(v, 0, FDN_PRE_MS - 1); break;
    case FDN_SIZE: f->size = dsp_clampf(v, 0, 1); break;
    case FDN_DECAY_S: f->decay_s = dsp_clampf(v, 0.1f, 12); break;
    case FDN_DAMP_HZ: f->damp_hz = dsp_clampf(v, 500, 20000); break;
    case FDN_MOD_DEPTH: f->mod_depth = dsp_clampf(v, 0, 1); break;
    case FDN_MOD_RATE: f->mod_rate = dsp_clampf(v, 0.05f, 5); break;
    case FDN_WIDTH: f->width = dsp_clampf(v, 0, 1); break;
    case FDN_MIX: f->mix = dsp_clampf(v, 0, 1); break;
    default: return DSP_EINVAL;
    }
    fdn_coefs(f);
    return 0;
}

static inline float read_line(const float *l, int w, float delay)
{
    float rp = (float)w - delay;
    while (rp < 0) rp += LINE_LEN;
    int i0 = (int)rp;
    float fr = rp - (float)i0;
    int i1 = i0 + 1; if (i1 >= LINE_LEN) i1 = 0;
    return l[i0] + fr * (l[i1] - l[i0]);
}

void mod_fdn_process_stereo(void *st, const float *in, float *out_l, float *out_r, int n)
{
    fdn_t *f = st;
    const float depth = f->mod_depth * 0.5e-3f * f->fs;   /* up to 0.5 ms */
    const float hh = 2.0f / FDN_N;
    const float in_gain = 1.0f / sqrtf((float)FDN_N);
    const float wl = 0.5f * (1.0f + f->width), wr = 0.5f * (1.0f - f->width);
    for (int k = 0; k < n; k++) {
        /* pre-delay */
        f->pre[f->pre_w] = in[k];
        int rd = f->pre_w - f->pre_len; if (rd < 0) rd += PRE_LEN;
        float x = f->pre[rd];
        if (++f->pre_w >= PRE_LEN) f->pre_w = 0;

        float o[FDN_N], sum = 0;
        for (int i = 0; i < FDN_N; i++) {
            float d = depth > 0.0f ? f->len[i] + depth * (1.0f + sinf(f->phase[i])) : f->len[i];
            f->phase[i] += f->dphase * (1.0f + 0.07f * i);
            if (f->phase[i] > 6.2831853f) f->phase[i] -= 6.2831853f;
            float v = read_line(f->line[i], f->w, d) * f->g[i];
            f->lp[i] = v + f->damp_a * (f->lp[i] - v);    /* one-pole low-pass */
            o[i] = f->lp[i];
            sum += o[i];
        }
        sum *= hh;
        f->denorm = -f->denorm;
        for (int i = 0; i < FDN_N; i++) {
            float sgn = (i & 1) ? -1.0f : 1.0f;
            f->line[i][f->w] = (o[i] - sum) + sgn * x * in_gain + f->denorm;
        }
        if (++f->w >= LINE_LEN) f->w = 0;
        float l = o[0] - o[2] + o[4] - o[6];
        float r = o[1] - o[3] + o[5] - o[7];
        out_l[k] = 0.5f * (wl * l + wr * r);
        out_r[k] = 0.5f * (wl * r + wr * l);
    }
}

static void fdn_process(void *st, float *b, int n)
{
    fdn_t *f = st;
    float l[DSP_BLOCK], r[DSP_BLOCK];
    mod_fdn_process_stereo(st, b, l, r, n);
    for (int i = 0; i < n; i++) b[i] = b[i] * (1.0f - f->mix) + 0.5f * (l[i] + r[i]) * f->mix;
}
const dsp_module_vt mod_fdn_vt = { "fdn", fdn_size, fdn_init, fdn_reset, fdn_set, fdn_process, NULL };
