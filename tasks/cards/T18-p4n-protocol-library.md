# T18 — P4N protocol library

- Phase: 4
- Kind: lib
- Depends on: T01
- Status: open

## Goal

Pack/unpack of audio packets shared by firmware, PC client and ASIO driver. Spec in docs/p4n-protocol.md.

## Files

- lib/p4n/p4n.h/.c
- docs/p4n-protocol.md
- host/test_p4n.c

## Interface

```c
#define P4N_MAGIC 0x3450u   /* "P4" little-endian */
#define P4N_VERSION 1
#pragma pack(push,1)
typedef struct { uint16_t magic; uint8_t version; uint8_t nch; uint32_t seq; uint64_t sample_index; } p4n_hdr_t; /* 16 B */
#pragma pack(pop)
/* payload: frames interleaved, 24-bit signed little-endian packed (3 B/sample) */
int p4n_pack(uint8_t *out, size_t cap, const p4n_hdr_t *h, const int32_t *frames /*s24 in low bits*/, int nframes);
int p4n_unpack(const uint8_t *in, size_t len, p4n_hdr_t *h, int32_t *frames, int max_frames); /* returns nframes or <0 */
```

## Tests

- [ ] round trip of random s24 data is bit-exact
- [ ] bad magic / short length / nch*frames overflow -> negative return, no write past buffers (fuzz 1e5 random inputs)

## Acceptance

- [ ] protocol doc includes byte layout table and an example hex dump
