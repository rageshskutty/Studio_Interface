#include "mixer.h"

/* Linear pan law with unity at the extremes: pan=-1 -> (1,0), 0 -> (1,1), +1 -> (0,1).
 * Unity centre keeps a centred mono mic at its recorded level in both ears. */
static void pan_gains(float p, float *l, float *r)
{
    if (p < -1) p = -1;
    if (p > 1) p = 1;
    *l = p > 0 ? 1.0f - p : 1.0f;
    *r = p < 0 ? 1.0f + p : 1.0f;
}

void mixer_process(const mixer_cfg_t *m, const float *dry, const float *wet,
                   const float *play, float *out_hp, float *out_line, int n)
{
    float l0, r0, l1, r1;
    pan_gains(m->pan[0], &l0, &r0);
    pan_gains(m->pan[1], &l1, &r1);
    for (int i = 0; i < n; i++) {
        float d0 = dry[2 * i] * m->dry_gain[0], d1 = dry[2 * i + 1] * m->dry_gain[1];
        float dl = d0 * l0 + d1 * l1, dr = d0 * r0 + d1 * r1;
        float pl = play[2 * i] * m->play_gain, pr = play[2 * i + 1] * m->play_gain;
        out_hp[2 * i]     = dl + wet[2 * i] * m->wet_gain + pl;
        out_hp[2 * i + 1] = dr + wet[2 * i + 1] * m->wet_gain + pr;
        out_line[2 * i]     = pl + m->line_dry * dl;
        out_line[2 * i + 1] = pr + m->line_dry * dr;
    }
}
