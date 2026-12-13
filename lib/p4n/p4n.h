/* P4N audio packet format. See docs/p4n-protocol.md. Portable C11. */
#ifndef P4N_H
#define P4N_H
#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define P4N_MAGIC        0x3450u   /* bytes 0x50 0x34 = "P4" */
#define P4N_VERSION      1u
#define P4N_HDR_BYTES    16u
#define P4N_BYTES_PER_S  3u        /* 24-bit packed */
#define P4N_MAX_CH       16u

typedef struct {
    uint16_t magic;
    uint8_t  version;
    uint8_t  nch;
    uint32_t seq;
    uint64_t sample_index;
} p4n_hdr_t;

#define P4N_EINVAL   (-1)   /* bad argument */
#define P4N_ESPACE   (-2)   /* output buffer too small */
#define P4N_EMAGIC   (-3)   /* wrong magic or version */
#define P4N_ELEN     (-4)   /* length not header + whole frames */

/* Size in bytes of a packet with nch channels and nframes frames. */
size_t p4n_packet_bytes(unsigned nch, unsigned nframes);

/* frames: interleaved, signed 24-bit values held in int32 (low 24 bits used, sign-extended).
 * Values outside the 24-bit range are clipped. Returns bytes written or a negative error. */
int p4n_pack(uint8_t *out, size_t cap, const p4n_hdr_t *h, const int32_t *frames, int nframes);

/* Returns number of frames decoded or a negative error. Never writes past
 * frames[max_frames * h->nch]. */
int p4n_unpack(const uint8_t *in, size_t len, p4n_hdr_t *h, int32_t *frames, int max_frames);

#ifdef __cplusplus
}
#endif
#endif
