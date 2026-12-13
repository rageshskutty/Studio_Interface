/* On-box monitor mixer: dry mics, wet (effects) return and PC playback into
 * separate headphone and line buses. */
#ifndef MIXER_H
#define MIXER_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float dry_gain[2];   /* per mic, linear */
    float wet_gain;      /* stereo wet return, linear */
    float play_gain;     /* PC playback, linear */
    float pan[2];        /* per mic, -1 = left .. +1 = right */
    float line_dry;      /* 0 = line bus gets playback only, 1 = also dry mics */
} mixer_cfg_t;

/* All buffers interleaved stereo (n frames) except dry, which is interleaved 2 mics. */
void mixer_process(const mixer_cfg_t *m, const float *dry, const float *wet,
                   const float *play, float *out_hp, float *out_line, int n);

#ifdef __cplusplus
}
#endif
#endif
