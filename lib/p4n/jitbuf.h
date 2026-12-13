/* Playback jitter buffer for P4N packets, ordered by sequence number.
 * Single producer (network task) / single consumer (audio task).
 * Slots are indexed by seq % JITBUF_SLOTS, so late, duplicate and reordered
 * packets are handled without locks: the consumer reads exactly one block per
 * call and plays zeros when the expected packet is missing. */
#ifndef JITBUF_H
#define JITBUF_H
#include <stdint.h>
#include <stdatomic.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define JITBUF_SLOTS     8
#define JITBUF_MAX_SAMP  (32 * 2)   /* frames per block * channels */

typedef struct {
    _Atomic uint64_t tag;     /* (uint64)seq + 1; 0 = empty (64-bit so seq 0xFFFFFFFF is valid) */
    int32_t data[JITBUF_MAX_SAMP];
} jitbuf_slot_t;

typedef struct {
    jitbuf_slot_t slot[JITBUF_SLOTS];
    uint32_t next_seq;          /* consumer: next seq to play */
    bool     started;
    uint32_t depth;             /* packets of delay before playing the first one */
    int      samples;           /* samples per block (frames * channels) */
    /* stats (consumer-owned except rx_* which the producer owns) */
    uint32_t played, underruns, rx_late, rx_dup;
} jitbuf_t;

void jitbuf_init(jitbuf_t *j, uint32_t depth_packets, int samples_per_block);
/* Producer. Returns false if the packet is too late or a duplicate. */
bool jitbuf_put(jitbuf_t *j, uint32_t seq, const int32_t *samples);
/* Consumer: copies one block into out (zeros on underrun). */
void jitbuf_get(jitbuf_t *j, int32_t *out);

#ifdef __cplusplus
}
#endif
#endif
