/* RBJ Audio-EQ-Cookbook biquads, transposed direct form II, float32. */
#ifndef BIQUAD_H
#define BIQUAD_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BQ_BYPASS = 0, BQ_LOWPASS, BQ_HIGHPASS, BQ_BANDPASS, BQ_NOTCH,
    BQ_PEAK, BQ_LOWSHELF, BQ_HIGHSHELF, BQ_TYPE_COUNT
} biquad_type_t;

typedef struct { float b0, b1, b2, a1, a2; } biquad_coef_t;   /* a0 normalised to 1 */
typedef struct { float z1, z2; } biquad_state_t;

void biquad_design(biquad_coef_t *c, biquad_type_t t, float fs, float f0, float q, float gain_db);
void biquad_process(const biquad_coef_t *c, biquad_state_t *s, float *buf, int n);
static inline float biquad_tick(const biquad_coef_t *c, biquad_state_t *s, float x)
{
    float y = c->b0 * x + s->z1;
    s->z1 = c->b1 * x - c->a1 * y + s->z2;
    s->z2 = c->b2 * x - c->a2 * y;
    return y;
}

#ifdef __cplusplus
}
#endif
#endif
