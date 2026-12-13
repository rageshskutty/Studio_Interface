#include "test.h"
#include "chain.h"
#include "modules.h"
#include <stdlib.h>

/* Schroeder backward integration; T30 from -5 to -35 dB, extrapolated to 60 dB */
static double rt60(const float *h, int n, float fs)
{
    double *e = malloc(sizeof(double) * n), acc = 0;
    for (int i = n - 1; i >= 0; i--) { acc += (double)h[i] * h[i]; e[i] = acc; }
    int i5 = -1, i35 = -1;
    for (int i = 0; i < n; i++) {
        double db = 10 * log10(e[i] / e[0] + 1e-30);
        if (i5 < 0 && db <= -5) i5 = i;
        if (i35 < 0 && db <= -35) { i35 = i; break; }
    }
    free(e);
    return (i5 < 0 || i35 < 0) ? -1 : 2.0 * (i35 - i5) / fs;
}

int main(void)
{
    const dsp_module_vt *m[] = { &mod_fdn_vt };
    size_t need = dsp_chain_arena_need(m, 1, 48000);
    printf("  FDN state %zu bytes\n", need);
    CHECK(need <= 160 * 1024, "state %zu > 160 KB", need);
    void *arena = malloc(need);
    const float decays[3] = { 0.5f, 1.5f, 4.0f };
    for (int d = 0; d < 3; d++) {
        dsp_chain_t c; dsp_chain_init(&c, m, 1, 48000, arena, need);
        dsp_chain_set(&c, 0, FDN_DECAY_S, decays[d]); dsp_chain_set(&c, 0, FDN_DAMP_HZ, 20000);
        dsp_chain_set(&c, 0, FDN_MOD_DEPTH, 0); dsp_chain_set(&c, 0, FDN_PREDELAY_MS, 0);
        dsp_chain_set(&c, 0, FDN_MIX, 1);
        int n = (int)(48000 * decays[d] * 1.5f) / DSP_BLOCK * DSP_BLOCK;
        float *h = calloc((size_t)n, sizeof(float));
        h[0] = 1.0f;
        for (int k = 0; k < n / DSP_BLOCK; k++) dsp_chain_process(&c, h + k * DSP_BLOCK, DSP_BLOCK);
        double t = rt60(h, n, 48000);
        printf("  decay %.1f s -> measured RT60 %.3f s\n", decays[d], t);
        CHECK(fabs(t - decays[d]) <= 0.1 * decays[d], "RT60 %g vs %g", t, decays[d]);
        free(h);
    }
    free(arena);
    TEST_END();
}
