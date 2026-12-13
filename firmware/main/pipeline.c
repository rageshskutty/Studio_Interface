#include "pipeline.h"
#include "modules.h"
#include "audio_io.h"
#include "esp_heap_caps.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <math.h>

static const char *TAG = "pipeline";
pipeline_t g_pl;

static const dsp_module_vt *const VOCAL[PL_M_COUNT] = {
    &mod_hpf_vt, &mod_dyneq_vt, &mod_comp_vt, &mod_sat_vt, &mod_eq_vt, &mod_deess_vt
};
static const dsp_module_vt *const REVERB[1] = { &mod_fdn_vt };
static const dsp_module_vt *const LIMIT[1] = { &mod_limit_vt };

static void *arena(size_t n)
{
    /* internal SRAM first (the reverb's delay lines must not live in PSRAM), PSRAM as fallback */
    void *p = heap_caps_malloc(n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!p) { p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM); ESP_LOGW(TAG, "arena of %u B in PSRAM", (unsigned)n); }
    return p;
}

static int mk(dsp_chain_t *c, const dsp_module_vt *const *m, int n)
{
    size_t need = dsp_chain_arena_need(m, n, AUDIO_FS);
    void *a = arena(need);
    return a ? dsp_chain_init(c, m, n, AUDIO_FS, a, need) : DSP_ENOMEM;
}

int pipeline_init(void)
{
    memset(&g_pl, 0, sizeof g_pl);
    g_pl.mic_slot[0] = 0; g_pl.mic_slot[1] = 1;               /* input mode A */
    g_pl.pan[0] = -0.3f; g_pl.pan[1] = 0.3f;
    g_pl.reverb_send[0] = g_pl.reverb_send[1] = 0.25f;
    g_pl.mix = (mixer_cfg_t){ .dry_gain = { 0, 0 }, .wet_gain = 1, .play_gain = 1, .pan = { 0, 0 }, .line_dry = 0 };
    int r = 0;
    for (int i = 0; i < 2; i++) r |= mk(&g_pl.chain[i], VOCAL, PL_M_COUNT);
    r |= mk(&g_pl.reverb, REVERB, 1);
    for (int i = 0; i < 2; i++) r |= mk(&g_pl.limit[i], LIMIT, 1);
    dsp_chain_set(&g_pl.reverb, 0, FDN_MIX, 1.0f);
    jitbuf_init(&g_pl.play, 2, PL_FRAMES * 2);
    ESP_LOGI(TAG, "init %s, chain latency %d samples", r ? "FAILED" : "ok", dsp_chain_latency(&g_pl.chain[0]));
    return r;
}

static inline float s2f(int32_t v) { return (float)v * (1.0f / 2147483648.0f); }
static inline int32_t f2s(float x)
{
    if (x >= 1.0f) return INT32_MAX;
    if (x <= -1.0f) return INT32_MIN;
    return (int32_t)(x * 2147483648.0f);
}
static inline int32_t f2s24(float x)
{
    if (x >= 1.0f) return 8388607;
    if (x <= -1.0f) return -8388608;
    return (int32_t)lrintf(x * 8388607.0f);
}

void pipeline_block(const int32_t *rx, int32_t *tx, void *user)
{
    pipeline_t *p = &g_pl;
    float dry[2][PL_FRAMES], wet[2][PL_FRAMES], rvl[PL_FRAMES], rvr[PL_FRAMES], send[PL_FRAMES];
    float dry_i[PL_FRAMES * 2], wet_i[PL_FRAMES * 2], play_f[PL_FRAMES * 2], hp[PL_FRAMES * 2], line[PL_FRAMES * 2];
    int32_t play_s[PL_FRAMES * 2];

    for (int m = 0; m < 2; m++) {
        float pk = 0;
        for (int i = 0; i < PL_FRAMES; i++) {
            float v = s2f(rx[i * AUDIO_RX_SLOTS + p->mic_slot[m]]);
            dry[m][i] = wet[m][i] = v;
            float a = fabsf(v); if (a > pk) pk = a;
        }
        p->meter_in[m] = fmaxf(pk, p->meter_in[m] * 0.99f);
        dsp_chain_process(&p->chain[m], wet[m], PL_FRAMES);
    }
    /* reverb send (mono sum of both processed mics) */
    for (int i = 0; i < PL_FRAMES; i++) send[i] = wet[0][i] * p->reverb_send[0] + wet[1][i] * p->reverb_send[1];
    mod_fdn_process_stereo(dsp_chain_state(&p->reverb, 0), send, rvl, rvr, PL_FRAMES);

    /* wet stereo bus: panned processed mics + reverb return */
    for (int i = 0; i < PL_FRAMES; i++) {
        float l = 0, r = 0;
        for (int m = 0; m < 2; m++) {
            float pn = p->pan[m];
            l += wet[m][i] * (pn > 0 ? 1.0f - pn : 1.0f);
            r += wet[m][i] * (pn < 0 ? 1.0f + pn : 1.0f);
        }
        wet_i[2 * i] = l + rvl[i]; wet_i[2 * i + 1] = r + rvr[i];
        dry_i[2 * i] = dry[0][i]; dry_i[2 * i + 1] = dry[1][i];
    }

    /* PC playback from the jitter buffer */
    jitbuf_get(&p->play, play_s);
    for (int i = 0; i < PL_FRAMES * 2; i++) play_f[i] = (float)play_s[i] * (1.0f / 8388608.0f);

    mixer_process(&p->mix, dry_i, wet_i, play_f, hp, line, PL_FRAMES);
    float hl[PL_FRAMES], hr[PL_FRAMES];
    for (int i = 0; i < PL_FRAMES; i++) { hl[i] = hp[2 * i]; hr[i] = hp[2 * i + 1]; }
    dsp_chain_process(&p->limit[0], hl, PL_FRAMES);
    dsp_chain_process(&p->limit[1], hr, PL_FRAMES);

    /* v1 hardware has one stereo DAC: headphone and line outputs carry the same mix (slots 0-1) */
    memset(tx, 0, sizeof(int32_t) * PL_FRAMES * AUDIO_TX_SLOTS);
    float pkl = 0, pkr = 0;
    for (int i = 0; i < PL_FRAMES; i++) {
        tx[i * AUDIO_TX_SLOTS + 0] = f2s(hl[i]);
        tx[i * AUDIO_TX_SLOTS + 1] = f2s(hr[i]);
        pkl = fmaxf(pkl, fabsf(hl[i])); pkr = fmaxf(pkr, fabsf(hr[i]));
    }
    p->meter_out[0] = fmaxf(pkl, p->meter_out[0] * 0.99f);
    p->meter_out[1] = fmaxf(pkr, p->meter_out[1] * 0.99f);
    (void)line;

    /* capture block for the PC */
    uint32_t h = atomic_load_explicit(&p->cap_head, memory_order_relaxed);
    uint32_t t = atomic_load_explicit(&p->cap_tail, memory_order_acquire);
    if (h - t < PL_CAP_SLOTS) {
        pl_cap_block_t *b = &p->cap[h % PL_CAP_SLOTS];
        b->seq = h; b->sample_index = p->sample_index;
        for (int i = 0; i < PL_FRAMES; i++) {
            b->s[4 * i + 0] = f2s24(dry[0][i]);
            b->s[4 * i + 1] = f2s24(dry[1][i]);
            b->s[4 * i + 2] = f2s24(wet_i[2 * i]);
            b->s[4 * i + 3] = f2s24(wet_i[2 * i + 1]);
        }
        atomic_store_explicit(&p->cap_head, h + 1, memory_order_release);
    } else {
        p->cap_dropped++;
    }
    p->sample_index += PL_FRAMES;
    if (p->net_task) xTaskNotifyGive((TaskHandle_t)p->net_task);   /* never blocks */
}

int pipeline_cap_pop(pl_cap_block_t *out)
{
    uint32_t t = atomic_load_explicit(&g_pl.cap_tail, memory_order_relaxed);
    uint32_t h = atomic_load_explicit(&g_pl.cap_head, memory_order_acquire);
    if (t == h) return 0;
    *out = g_pl.cap[t % PL_CAP_SLOTS];
    atomic_store_explicit(&g_pl.cap_tail, t + 1, memory_order_release);
    return 1;
}
