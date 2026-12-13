#include "test.h"
#include "p4n.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static uint32_t rng = 12345;
static uint32_t rnd(void) { rng = rng * 1664525u + 1013904223u; return rng; }

int main(void)
{
    /* round trip, 4 ch x 32 frames, random s24 */
    int32_t in[128], out[128];
    for (int i = 0; i < 128; i++) { int32_t v = (int32_t)(rnd() & 0xFFFFFF); if (v & 0x800000) v -= 0x1000000; in[i] = v; }
    in[0] = 8388607; in[1] = -8388608;
    uint8_t pkt[1024];
    p4n_hdr_t h = { P4N_MAGIC, P4N_VERSION, 4, 0xDEADBEEF, 0x123456789ABCull }, h2;
    int len = p4n_pack(pkt, sizeof pkt, &h, in, 32);
    CHECK(len == 16 + 384, "len %d", len);
    CHECK(pkt[0] == 0x50 && pkt[1] == 0x34, "magic bytes %02x %02x", pkt[0], pkt[1]);
    int nf = p4n_unpack(pkt, (size_t)len, &h2, out, 32);
    CHECK(nf == 32, "nf %d", nf);
    CHECK(memcmp(in, out, sizeof in) == 0, "payload mismatch");
    CHECK(h2.seq == h.seq && h2.sample_index == h.sample_index && h2.nch == 4, "header mismatch");

    /* clipping of out-of-range values */
    int32_t big[2] = { 9000000, -9000000 }, back[2];
    p4n_hdr_t h1 = { P4N_MAGIC, P4N_VERSION, 2, 0, 0 };
    len = p4n_pack(pkt, sizeof pkt, &h1, big, 1);
    p4n_unpack(pkt, (size_t)len, &h2, back, 1);
    CHECK(back[0] == 8388607 && back[1] == -8388608, "clip %d %d", back[0], back[1]);

    /* errors */
    CHECK(p4n_pack(pkt, 10, &h, in, 32) == P4N_ESPACE, "small cap");
    CHECK(p4n_unpack(pkt, 5, &h2, out, 32) == P4N_ELEN, "short");
    len = p4n_pack(pkt, sizeof pkt, &h, in, 32);
    pkt[0] ^= 1; CHECK(p4n_unpack(pkt, (size_t)len, &h2, out, 32) == P4N_EMAGIC, "magic"); pkt[0] ^= 1;
    CHECK(p4n_unpack(pkt, (size_t)len - 1, &h2, out, 32) == P4N_ELEN, "partial frame");
    CHECK(p4n_unpack(pkt, (size_t)len, &h2, out, 31) == P4N_ESPACE, "max_frames");

    /* fuzz: random bytes and lengths must never write past the guard */
    static int32_t fz[64 + 16];
    int bad = 0;
    for (int it = 0; it < 100000; it++) {
        uint8_t buf[600];
        size_t l = rnd() % sizeof buf;
        for (size_t i = 0; i < l; i++) buf[i] = (uint8_t)rnd();
        if (rnd() & 1 && l >= 4) { buf[0] = 0x50; buf[1] = 0x34; buf[2] = 1; }
        for (int i = 0; i < 16; i++) fz[64 + i] = 0x5A5A5A5A;
        int r = p4n_unpack(buf, l, &h2, fz, 64 / 16 > 0 ? 4 : 0);  /* room for 4 frames x up to 16 ch */
        (void)r;
        for (int i = 0; i < 16; i++) if (fz[64 + i] != 0x5A5A5A5A) bad++;
    }
    CHECK(bad == 0, "fuzz wrote past buffer %d times", bad);
    TEST_END();
}
