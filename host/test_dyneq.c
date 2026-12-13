#include "test.h"
#include "chain.h"
#include "modules.h"
#include "biquad.h"

static uint8_t arena[8192];

int main(void)
{
    /* band 0: peak 1 kHz q 1 +4 dB, threshold 0 dBFS -> a -30 dBFS signal never triggers:
       output must match the static biquad within 1e-5 */
    const dsp_module_vt *m[] = { &mod_dyneq_vt };
    dsp_chain_t c; dsp_chain_init(&c, m, 1, 48000, arena, sizeof arena);
    dsp_chain_set(&c, 0, DYNEQ_ID(0, DQ_TYPE), BQ_PEAK);
    dsp_chain_set(&c, 0, DYNEQ_ID(0, DQ_FREQ), 1000);
    dsp_chain_set(&c, 0, DYNEQ_ID(0, DQ_GAIN), 4);
    dsp_chain_set(&c, 0, DYNEQ_ID(0, DQ_THRESH), 0);
    biquad_coef_t bc; biquad_state_t bs = { 0, 0 };
    biquad_design(&bc, BQ_PEAK, 48000, 1000, 1.0f, 4);
    double ph = 0, err = 0;
    for (int k = 0; k < 200; k++) {
        float a[DSP_BLOCK], b[DSP_BLOCK];
        for (int i = 0; i < DSP_BLOCK; i++) { a[i] = b[i] = 0.0316f * (float)sin(ph); ph += 2 * M_PI * 1300 / 48000.0; }
        dsp_chain_process(&c, a, DSP_BLOCK);
        biquad_process(&bc, &bs, b, DSP_BLOCK);
        for (int i = 0; i < DSP_BLOCK; i++) err = fmax(err, fabs(a[i] - b[i]));
    }
    CHECK(err < 1e-5, "below threshold == static EQ, max err %g", err);

    /* above threshold: band cut of a loud 3 kHz tone with thr -20, ratio 4, range 6, gain 0 -> ~ -6 dB (range-limited) */
    dsp_chain_init(&c, m, 1, 48000, arena, sizeof arena);
    dsp_chain_set(&c, 0, DYNEQ_ID(0, DQ_TYPE), BQ_PEAK);
    dsp_chain_set(&c, 0, DYNEQ_ID(0, DQ_FREQ), 3000);
    dsp_chain_set(&c, 0, DYNEQ_ID(0, DQ_THRESH), -20);
    dsp_chain_set(&c, 0, DYNEQ_ID(0, DQ_RATIO), 4);
    dsp_chain_set(&c, 0, DYNEQ_ID(0, DQ_RANGE), 6);
    float pk = 0; ph = 0;
    for (int k = 0; k < 1500; k++) {
        float a[DSP_BLOCK];
        for (int i = 0; i < DSP_BLOCK; i++) { a[i] = 0.5f * (float)sin(ph); ph += 2 * M_PI * 3000 / 48000.0; }
        dsp_chain_process(&c, a, DSP_BLOCK);
        if (k > 1400) for (int i = 0; i < DSP_BLOCK; i++) if (fabsf(a[i]) > pk) pk = fabsf(a[i]);
    }
    float db = 20 * log10f(pk / 0.5f);
    printf("  loud 3 kHz through dynamic band: %.2f dB\n", db);
    CHECK_NEAR(db, -6.0, 0.3, "range-limited cut");
    TEST_END();
}
