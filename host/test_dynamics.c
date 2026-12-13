#include "test.h"
#include "chain.h"
#include "modules.h"

static uint8_t arena[8192];

static void run_const(dsp_chain_t *c, float *out_last, int blocks, float amp, int sine)
{
    static double ph = 0;
    float b[DSP_BLOCK];
    for (int k = 0; k < blocks; k++) {
        for (int i = 0; i < DSP_BLOCK; i++) {
            b[i] = sine ? amp * (float)sin(ph) : amp;
            ph += 2 * M_PI * 1000.0 / 48000.0;
        }
        dsp_chain_process(c, b, DSP_BLOCK);
        if (out_last) for (int i = 0; i < DSP_BLOCK; i++) out_last[i] = b[i];
    }
}

int main(void)
{
    const dsp_module_vt *mods[] = { &mod_comp_vt };
    dsp_chain_t c;
    /* static curve: RMS detector (sine-calibrated), thr -20, ratio 4, knee 0 */
    float worst = 0;
    for (int L = -40; L <= 0; L += 5) {
        dsp_chain_init(&c, mods, 1, 48000, arena, sizeof arena);
        dsp_chain_set(&c, 0, COMP_THRESH, -20); dsp_chain_set(&c, 0, COMP_RATIO, 4);
        dsp_chain_set(&c, 0, COMP_KNEE, 0); dsp_chain_set(&c, 0, COMP_RMS_MIX, 1);
        float amp = powf(10, L / 20.0f), pk = 0, b[DSP_BLOCK];
        run_const(&c, NULL, 1500, amp, 1);   /* 1 s settle */
        for (int k = 0; k < 60; k++) { run_const(&c, b, 1, amp, 1); for (int i = 0; i < DSP_BLOCK; i++) if (fabsf(b[i]) > pk) pk = fabsf(b[i]); }
        float want = L <= -20 ? (float)L : -20 + (L + 20) / 4.0f;
        float got = 20 * log10f(pk);
        if (fabsf(got - want) > worst) worst = fabsf(got - want);
        CHECK_NEAR(got, want, 0.2, "static curve");
    }
    printf("  static curve worst error %.3f dB\n", worst);

    /* attack: peak detector, DC step from 0 to 0 dBFS, thr -20 ratio inf-ish -> target GR ~ 19.6 dB */
    dsp_chain_init(&c, mods, 1, 48000, arena, sizeof arena);
    dsp_chain_set(&c, 0, COMP_THRESH, -20); dsp_chain_set(&c, 0, COMP_RATIO, 50);
    dsp_chain_set(&c, 0, COMP_KNEE, 0); dsp_chain_set(&c, 0, COMP_RMS_MIX, 0);
    dsp_chain_set(&c, 0, COMP_ATTACK_MS, 10); dsp_chain_set(&c, 0, COMP_RELEASE_MS, 100);
    float target = 20.0f * (1 - 1 / 50.0f), t63 = -1;
    for (int k = 0; k < 100 && t63 < 0; k++) {
        float b[DSP_BLOCK];
        for (int i = 0; i < DSP_BLOCK; i++) b[i] = 1.0f;
        dsp_chain_process(&c, b, DSP_BLOCK);
        for (int i = 0; i < DSP_BLOCK && t63 < 0; i++) {
            float gr = -20 * log10f(b[i]);
            if (gr >= 0.632f * target) t63 = (k * DSP_BLOCK + i + 1) / 48.0f;
        }
    }
    CHECK_NEAR(t63, 10.0, 1.0, "attack 63% time ms");

    /* limiter: +12 dB overdriven noise never exceeds -0.3 dBFS */
    const dsp_module_vt *lm[] = { &mod_limit_vt };
    dsp_chain_init(&c, lm, 1, 48000, arena, sizeof arena);
    float ceil_lin = powf(10, -0.3f / 20), mx = 0; uint32_t r = 1;
    for (int k = 0; k < 3000; k++) {
        float b[DSP_BLOCK];
        for (int i = 0; i < DSP_BLOCK; i++) { r = r * 1664525u + 1013904223u; b[i] = 4.0f * ((float)(r >> 8) / 8388608.0f - 1.0f); }
        dsp_chain_process(&c, b, DSP_BLOCK);
        for (int i = 0; i < DSP_BLOCK; i++) if (fabsf(b[i]) > mx) mx = fabsf(b[i]);
    }
    CHECK(mx <= ceil_lin, "limiter peak %.7f > ceiling %.7f", mx, ceil_lin);

    /* de-esser: 7 kHz tone above threshold is reduced, 500 Hz tone is not */
    const dsp_module_vt *dm[] = { &mod_deess_vt };
    float lvl[2]; const float fr[2] = { 7000, 500 };
    for (int t = 0; t < 2; t++) {
        dsp_chain_init(&c, dm, 1, 48000, arena, sizeof arena);
        double ph = 0; float pk = 0;
        for (int k = 0; k < 600; k++) {
            float b[DSP_BLOCK];
            for (int i = 0; i < DSP_BLOCK; i++) { b[i] = 0.5f * (float)sin(ph); ph += 2 * M_PI * fr[t] / 48000.0; }
            dsp_chain_process(&c, b, DSP_BLOCK);
            if (k > 500) for (int i = 0; i < DSP_BLOCK; i++) if (fabsf(b[i]) > pk) pk = fabsf(b[i]);
        }
        lvl[t] = 20 * log10f(pk / 0.5f);
    }
    printf("  de-esser: 7 kHz %.2f dB, 500 Hz %.2f dB\n", lvl[0], lvl[1]);
    CHECK(lvl[0] < -3.0f, "7 kHz reduced: %g", lvl[0]);
    CHECK(lvl[1] > -0.5f, "500 Hz untouched: %g", lvl[1]);
    TEST_END();
}
