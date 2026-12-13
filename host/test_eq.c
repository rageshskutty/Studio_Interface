#include "test.h"
#include "biquad.h"
#include "chain.h"
#include "modules.h"
#include <stdlib.h>

int main(void)
{
    FILE *f = fopen(VECTORS_DIR "/eq_ref.txt", "r");
    CHECK(f != NULL, "open vectors");
    if (!f) TEST_END();
    int t, n = 0; float fs, f0, q, g;
    while (fscanf(f, "%d %f %f %f %f", &t, &fs, &f0, &q, &g) == 5) {
        double ref[256], err = 0, pw = 0;
        for (int i = 0; i < 256; i++) if (fscanf(f, "%lf", &ref[i]) != 1) return 1;
        biquad_coef_t c; biquad_state_t s = { 0, 0 };
        biquad_design(&c, (biquad_type_t)t, fs, f0, q, g);
        float x[256] = { 1.0f };
        biquad_process(&c, &s, x, 256);
        for (int i = 0; i < 256; i++) { err += (x[i] - ref[i]) * (x[i] - ref[i]); pw += ref[i] * ref[i]; }
        double rms = sqrt(err / 256);
        CHECK(rms < 1e-5, "design %d type %d f0 %g: rms err %g", n, t, f0, rms);
        n++;
    }
    fclose(f);
    CHECK(n == 20, "designs read %d", n);

    /* EQ module: all bands flat -> bit-exact passthrough; one band +6 dB peak at 1 kHz -> +6 dB at 1 kHz */
    static uint8_t arena[2048];
    const dsp_module_vt *mods[] = { &mod_eq_vt };
    dsp_chain_t ch; dsp_chain_init(&ch, mods, 1, 48000, arena, sizeof arena);
    float b[DSP_BLOCK]; int exact = 1;
    for (int i = 0; i < DSP_BLOCK; i++) b[i] = (float)i * 0.01f;
    dsp_chain_process(&ch, b, DSP_BLOCK);
    for (int i = 0; i < DSP_BLOCK; i++) exact &= b[i] == (float)i * 0.01f;
    CHECK(exact, "flat EQ is bit-exact passthrough");
    dsp_chain_set(&ch, 0, EQ_ID(2, EQ_GAIN), 6.0f);
    double ph = 0, pk = 0;
    for (int blk = 0; blk < 300; blk++) {
        for (int i = 0; i < DSP_BLOCK; i++) { b[i] = 0.1f * (float)sin(ph); ph += 2 * M_PI * 1000.0 / 48000.0; }
        dsp_chain_process(&ch, b, DSP_BLOCK);
        if (blk > 200) for (int i = 0; i < DSP_BLOCK; i++) if (fabsf(b[i]) > pk) pk = fabsf(b[i]);
    }
    CHECK_NEAR(20 * log10(pk / 0.1), 6.0, 0.05, "peak band gain at f0");
    TEST_END();
}
