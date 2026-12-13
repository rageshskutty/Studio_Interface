#include "p4n.h"
#include <string.h>

static void wr16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void wr32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i)); }
static void wr64(uint8_t *p, uint64_t v) { for (int i = 0; i < 8; i++) p[i] = (uint8_t)(v >> (8 * i)); }
static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t rd32(const uint8_t *p) { uint32_t v = 0; for (int i = 3; i >= 0; i--) v = (v << 8) | p[i]; return v; }
static uint64_t rd64(const uint8_t *p) { uint64_t v = 0; for (int i = 7; i >= 0; i--) v = (v << 8) | p[i]; return v; }

size_t p4n_packet_bytes(unsigned nch, unsigned nframes)
{
    return P4N_HDR_BYTES + (size_t)nch * nframes * P4N_BYTES_PER_S;
}

int p4n_pack(uint8_t *out, size_t cap, const p4n_hdr_t *h, const int32_t *frames, int nframes)
{
    if (!out || !h || (nframes > 0 && !frames) || nframes < 0 || h->nch == 0 || h->nch > P4N_MAX_CH)
        return P4N_EINVAL;
    size_t need = p4n_packet_bytes(h->nch, (unsigned)nframes);
    if (need > cap) return P4N_ESPACE;
    wr16(out, P4N_MAGIC);
    out[2] = P4N_VERSION;
    out[3] = h->nch;
    wr32(out + 4, h->seq);
    wr64(out + 8, h->sample_index);
    uint8_t *p = out + P4N_HDR_BYTES;
    size_t n = (size_t)nframes * h->nch;
    for (size_t i = 0; i < n; i++) {
        int32_t v = frames[i];
        if (v > 8388607) v = 8388607;
        if (v < -8388608) v = -8388608;
        uint32_t u = (uint32_t)v;
        p[0] = (uint8_t)u; p[1] = (uint8_t)(u >> 8); p[2] = (uint8_t)(u >> 16);
        p += 3;
    }
    return (int)need;
}

int p4n_unpack(const uint8_t *in, size_t len, p4n_hdr_t *h, int32_t *frames, int max_frames)
{
    if (!in || !h || max_frames < 0 || (max_frames > 0 && !frames)) return P4N_EINVAL;
    if (len < P4N_HDR_BYTES) return P4N_ELEN;
    if (rd16(in) != P4N_MAGIC || in[2] != P4N_VERSION) return P4N_EMAGIC;
    uint8_t nch = in[3];
    if (nch == 0 || nch > P4N_MAX_CH) return P4N_ELEN;
    size_t body = len - P4N_HDR_BYTES;
    size_t fbytes = (size_t)nch * P4N_BYTES_PER_S;
    if (body % fbytes) return P4N_ELEN;
    size_t nf = body / fbytes;
    if (nf > (size_t)max_frames) return P4N_ESPACE;
    h->magic = P4N_MAGIC; h->version = in[2]; h->nch = nch;
    h->seq = rd32(in + 4); h->sample_index = rd64(in + 8);
    const uint8_t *p = in + P4N_HDR_BYTES;
    size_t n = nf * nch;
    for (size_t i = 0; i < n; i++) {
        uint32_t u = (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16);
        if (u & 0x800000u) u |= 0xFF000000u;
        frames[i] = (int32_t)u;
        p += 3;
    }
    return (int)nf;
}
