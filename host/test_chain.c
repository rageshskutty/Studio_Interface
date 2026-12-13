#include "test.h"
#include "chain.h"
#include "modules.h"
#include <string.h>

int main(void)
{
    static uint8_t arena[4096];
    const dsp_module_vt *mods[] = { &mod_gain_vt };
    dsp_chain_t c;
    CHECK(dsp_chain_init(&c, mods, 1, 48000, arena, 8) == DSP_ENOMEM, "small arena -> ENOMEM");
    CHECK(dsp_chain_init(&c, mods, 1, 48000, arena, sizeof arena) == 0, "init");
    /* step gain 0 dB -> -6.02 dB (x0.5): linear ramp over 5 ms = 240 samples.
       No zipper = no sample-to-sample jump larger than the ramp slope (0.5/240). */
    dsp_chain_set(&c, 0, GAIN_DB, -6.0206f);
    float buf[DSP_BLOCK], prev = 1.0f, maxstep = 0;
    int blocks = 0;
    for (; blocks < 20; blocks++) {
        for (int i = 0; i < DSP_BLOCK; i++) buf[i] = 1.0f;
        dsp_chain_process(&c, buf, DSP_BLOCK);
        for (int i = 0; i < DSP_BLOCK; i++) { float s = fabsf(buf[i] - prev); if (s > maxstep) maxstep = s; prev = buf[i]; }
    }
    CHECK(maxstep <= 0.5f / 240.0f + 1e-6f, "max step %g (slope %g)", maxstep, 0.5f / 240.0f);
    CHECK_NEAR(prev, 0.5f, 1e-4, "settled gain");
    /* queue overflow is reported, not blocking */
    int fails = 0;
    for (int i = 0; i < DSP_CHAIN_QUEUE + 5; i++) if (dsp_chain_set(&c, 0, GAIN_DB, 0) != 0) fails++;
    CHECK(fails == 5 && c.dropped == 5, "queue full fails=%d", fails);
    CHECK(dsp_chain_set(&c, 3, 0, 0) == DSP_EINVAL, "bad module index");
    TEST_END();
}
