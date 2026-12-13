#include "jitbuf.h"
#include <string.h>

void jitbuf_init(jitbuf_t *j, uint32_t depth_packets, int samples_per_block)
{
    memset(j, 0, sizeof *j);
    if (depth_packets >= JITBUF_SLOTS) depth_packets = JITBUF_SLOTS - 1;
    if (samples_per_block > JITBUF_MAX_SAMP) samples_per_block = JITBUF_MAX_SAMP;
    j->depth = depth_packets;
    j->samples = samples_per_block;
}

bool jitbuf_put(jitbuf_t *j, uint32_t seq, const int32_t *samples)
{
    jitbuf_slot_t *s = &j->slot[seq % JITBUF_SLOTS];
    uint64_t tag = (uint64_t)seq + 1u;
    uint64_t cur = atomic_load_explicit(&s->tag, memory_order_acquire);
    if (cur == tag) { j->rx_dup++; return false; }
    if (j->started && (int32_t)(seq - j->next_seq) < 0) { j->rx_late++; return false; }
    memcpy(s->data, samples, sizeof(int32_t) * (size_t)j->samples);
    atomic_store_explicit(&s->tag, tag, memory_order_release);
    return true;
}

void jitbuf_get(jitbuf_t *j, int32_t *out)
{
    if (!j->started) {
        /* start once a packet has arrived and `depth` blocks have been waited */
        for (int i = 0; i < JITBUF_SLOTS; i++) {
            uint64_t t = atomic_load_explicit(&j->slot[i].tag, memory_order_acquire);
            if (t) {
                if (j->depth) { j->depth--; break; }
                j->started = true;
                j->next_seq = (uint32_t)(t - 1u);
                /* choose the oldest packet present */
                for (int k = 0; k < JITBUF_SLOTS; k++) {
                    uint64_t u = atomic_load_explicit(&j->slot[k].tag, memory_order_acquire);
                    if (u && (int32_t)((uint32_t)(u - 1u) - j->next_seq) < 0) j->next_seq = (uint32_t)(u - 1u);
                }
                break;
            }
        }
        if (!j->started) { memset(out, 0, sizeof(int32_t) * (size_t)j->samples); return; }
    }
    jitbuf_slot_t *s = &j->slot[j->next_seq % JITBUF_SLOTS];
    uint64_t tag = (uint64_t)j->next_seq + 1u;
    if (atomic_load_explicit(&s->tag, memory_order_acquire) == tag) {
        memcpy(out, s->data, sizeof(int32_t) * (size_t)j->samples);
        atomic_store_explicit(&s->tag, 0u, memory_order_release);
        j->played++;
    } else {
        memset(out, 0, sizeof(int32_t) * (size_t)j->samples);
        j->underruns++;
    }
    j->next_seq++;
}
