/* All effect modules and their parameter IDs. Parameter IDs are part of the
 * preset format (schema/preset.schema.json): never renumber, only append. */
#ifndef DSP_MODULES_H
#define DSP_MODULES_H
#include "dsp_module.h"

#ifdef __cplusplus
extern "C" {
#endif

/* High-pass, 2nd order: freq Hz, q */
enum { HPF_FREQ = 0, HPF_Q = 1 };
extern const dsp_module_vt mod_hpf_vt;

/* Static EQ, 5 bands. id = band * 4 + field; type = biquad_type_t as float */
#define EQ_BANDS 5
enum { EQ_TYPE = 0, EQ_FREQ = 1, EQ_Q = 2, EQ_GAIN = 3 };
#define EQ_ID(band, field) ((uint16_t)((band) * 4 + (field)))
extern const dsp_module_vt mod_eq_vt;

/* Compressor */
enum { COMP_THRESH = 0, COMP_RATIO, COMP_KNEE, COMP_ATTACK_MS, COMP_RELEASE_MS, COMP_MAKEUP, COMP_RMS_MIX };
extern const dsp_module_vt mod_comp_vt;
float mod_comp_gr_db(const void *st);   /* current gain reduction, dB >= 0, for meters */

/* De-esser: sidechain band-pass detector, full-band reduction */
enum { DEESS_FREQ = 0, DEESS_Q, DEESS_THRESH, DEESS_RATIO, DEESS_RANGE, DEESS_ATTACK_MS, DEESS_RELEASE_MS };
extern const dsp_module_vt mod_deess_vt;

/* Limiter: instant attack, ceiling never exceeded */
enum { LIM_CEILING = 0, LIM_RELEASE_MS = 1, LIM_INPUT_DB = 2 };
extern const dsp_module_vt mod_limit_vt;

/* Dynamic EQ, 4 bands. id = band * 9 + field */
#define DYNEQ_BANDS 4
enum { DQ_TYPE = 0, DQ_FREQ, DQ_Q, DQ_GAIN, DQ_THRESH, DQ_RATIO, DQ_ATTACK_MS, DQ_RELEASE_MS, DQ_RANGE, DQ_FIELDS };
#define DYNEQ_ID(band, field) ((uint16_t)((band) * DQ_FIELDS + (field)))
extern const dsp_module_vt mod_dyneq_vt;

/* Saturation, 2x oversampled with ADAA tanh */
enum { SAT_DRIVE = 0, SAT_ASYM, SAT_MIX, SAT_TONE_HZ, SAT_OUT };
extern const dsp_module_vt mod_sat_vt;

/* FDN reverb (send effect, mono in, stereo out). As a chain module, process()
 * outputs (L+R)/2 mixed by SAT-style wet/dry `mix`; use mod_fdn_process_stereo for the send bus. */
enum { FDN_PREDELAY_MS = 0, FDN_SIZE, FDN_DECAY_S, FDN_DAMP_HZ, FDN_MOD_DEPTH, FDN_MOD_RATE, FDN_WIDTH, FDN_MIX };
extern const dsp_module_vt mod_fdn_vt;
void mod_fdn_process_stereo(void *st, const float *in, float *out_l, float *out_r, int n);

/* Plain gain (used by tests and as an output trim): gain dB, smoothed over 5 ms */
enum { GAIN_DB = 0 };
extern const dsp_module_vt mod_gain_vt;

#ifdef __cplusplus
}
#endif
#endif
