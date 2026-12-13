/* Common effect-module interface. Portable C11, float32, no allocation.
 * process() runs on the audio core; set_param() is only called by the chain
 * at a block boundary (the chain queues requests from other threads). */
#ifndef DSP_MODULE_H
#define DSP_MODULE_H
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DSP_BLOCK 32
#define DSP_EINVAL (-22)
#define DSP_ENOMEM (-12)

typedef struct {
    const char *name;
    size_t (*state_size)(float fs);
    void   (*init)(void *st, float fs);
    void   (*reset)(void *st);
    int    (*set_param)(void *st, uint16_t id, float value);
    void   (*process)(void *st, float *buf, int n);       /* in place, mono, n <= DSP_BLOCK */
    int    (*latency)(const void *st);                     /* samples; may be NULL = 0 */
} dsp_module_vt;

static inline float dsp_db2lin(float db) { return __builtin_powf(10.0f, db * 0.05f); }
static inline float dsp_lin2db(float x) { return 20.0f * __builtin_log10f(x > 1e-20f ? x : 1e-20f); }
static inline float dsp_clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
/* one-pole smoothing coefficient for time constant t seconds */
static inline float dsp_tc(float t_s, float fs) { return t_s <= 0.0f ? 0.0f : __builtin_expf(-1.0f / (t_s * fs)); }

#ifdef __cplusplus
}
#endif
#endif
