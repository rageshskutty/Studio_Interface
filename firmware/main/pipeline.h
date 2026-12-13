/* Core-1 audio pipeline: TDM slots -> two vocal chains -> reverb send ->
 * monitor mixer -> limiter -> DAC slots, plus capture blocks for the PC. */
#ifndef PIPELINE_H
#define PIPELINE_H
#include <stdint.h>
#include <stdatomic.h>
#include "chain.h"
#include "mixer.h"
#include "jitbuf.h"

#define PL_FRAMES     32
#define PL_CAP_CH     4         /* mic1 dry, mic2 dry, wet L, wet R */
#define PL_CAP_SLOTS  16        /* capture ring depth (10.7 ms) */

typedef struct {
    uint32_t seq;
    uint64_t sample_index;
    int32_t  s[PL_FRAMES * PL_CAP_CH];
} pl_cap_block_t;

typedef struct {
    /* config (written by control on core 0, read by core 1; floats are atomic-sized on the P4) */
    uint8_t  mic_slot[2];          /* TDM slot per mic: mode A 0/1, mode B 0/4 */
    float    pan[2];
    float    reverb_send[2];       /* linear */
    mixer_cfg_t mix;
    /* engines */
    dsp_chain_t chain[2];
    dsp_chain_t reverb;            /* one mod_fdn instance (stereo via mod_fdn_process_stereo) */
    dsp_chain_t limit[2];          /* monitor limiter L/R */
    jitbuf_t   play;               /* PC playback, filled by net_audio on core 0 */
    /* capture ring: producer core 1, consumer core 0 */
    pl_cap_block_t cap[PL_CAP_SLOTS];
    _Atomic uint32_t cap_head, cap_tail;
    uint32_t cap_dropped;
    uint64_t sample_index;
    void    *net_task;             /* TaskHandle_t to notify per block */
    /* meters (peak, linear, decaying) */
    float meter_in[2], meter_out[2];
} pipeline_t;

extern pipeline_t g_pl;

/* Builds the default chains (hpf, dyneq, comp, sat, eq, deess) in PSRAM/SRAM arenas. */
int  pipeline_init(void);
/* The audio_io callback. */
void pipeline_block(const int32_t *rx, int32_t *tx, void *user);
/* Consumer side of the capture ring (core 0). Returns 1 if a block was copied. */
int  pipeline_cap_pop(pl_cap_block_t *out);
/* Index of each module in g_pl.chain[x], for control.c */
enum { PL_M_HPF = 0, PL_M_DYNEQ, PL_M_COMP, PL_M_SAT, PL_M_EQ, PL_M_DEESS, PL_M_COUNT };
#endif
